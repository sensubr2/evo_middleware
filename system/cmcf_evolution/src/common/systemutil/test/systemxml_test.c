/**
 * 
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 * 
 *************************************************************************
 *
 *  Project Name         : CMCF
 *  Task/Module Name     : Systemutil XML
 *  File Name            : systemxml_test.c
 *  Author               : T. Keerthi Kumar
 *  Originated           : 11/10/2011
 *
 *  Description          : Systemutil XML Unit test cases using CUnit framework.
 *
 *************************************************************************/

/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include <unistd.h>
#include <error.h>

#include "memman_api.h"
#include "mem_defs.h"
#include "memman.h"
#include "diag_log.h"
#include "systemutil_ctx.h"
#include "systemutil_xml.h"
#include "systemutil_xml_private.h"

#include <CUnit.h>
#ifdef CUNIT_USE_BASIC
#include "Basic.h"
#else   /* CUNIT_USE_BASIC */
#include "Automated.h"
#endif  /* CUNIT_USE_BASIC */


/******************************************************************************/
/*** M A C R O S **************************************************************/
/******************************************************************************/
#define XML_TRACE_SEGMENT_NAME "TEST_XML"

#define XML_SYSTEM_STATUS_SUCCESS    0x0U
#define XML_SYSTEM_STATUS_FAILURE    (-1)

#define NODE_NB 5

#define LOAD_XML_DOC_FROM_FILE  0   

/******************************************************************************/
/*** T Y P E   D E F I N I T I O N S ******************************************/
/******************************************************************************/


/******************************************************************************/
/*** G L O B A L  V A R I A B L E S *******************************************/
/******************************************************************************/

static  MEMMAN_API_MemoryPoolHandle *xml_mempool_handle;
static  SYSTEMUTIL_CTX_Context       xml_context_handle;

/* Initialized with DIAG_LOG_RegisterTraceSegment() */
static  DIAG_LOG_uiSegmentId_t       xml_segment_id;

SYSTEMUTIL_XML_Document_t g_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
SYSTEMUTIL_XML_Element_t g_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;

/******************************************************************************/
/***********************Local Function Declarations ***************************/
/******************************************************************************/
static void testSingleXMLInit(void);
static void testMultipleXMLInit(void);
static void testSingleXMLTerm(void);
static void testMultipleXMLTerm(void);

static void testGetNodeName(void);
static void testGetNodeValue(void);
static void testSetNodeValue(void);
static void testGetNodeType(void);
static void testGetParentNode(void);
static void testGetChildNodes(void);
static void testGetFirstChild(void);
static void testGetLastChild(void);
static void testGetPrevSibling(void);
static void testGetNextSibling(void);
static void testGetAttributes(void);
static void testGetOwnerDocument(void);
static void testGetNamespaceURI(void);
static void testGetNodePrefix(void);
static void testGetLocalName(void);
static void testNodeInsertBefore(void);
static void testNodeReplaceChild(void);
static void testNodeRemoveChild(void);
static void testNodeAppendChild(void);
static void testNodeHasChildNodes(void);
static void testCloneNode(void);
static void testNodeHasAttributes(void);
static void testNodeFree(void);

static void testAttributeFree(void);

static void testDocInit(void);
static void testCreateDoc(void);
static void testDocCreateElement(void);
static void testDocCreateTextNode(void);
static void testDocCreateAttribute(void);
static void testGetElementsByTagName(void);
static void testCreateElementNS(void);
static void testCreateAttributeNS(void);
static void testGetElementsByTagNameNS(void);
static void testGetElementByID(void);
static void testDocFree(void);
static void testDocImportNode(void);

static void testElementInit(void);
static void testElementGetTagName(void);
static void testElementGetAttribute(void);
static void testElementSetAttribute(void);
static void testElementRemoveAttribute(void);
static void testElementGetAttributeNode (void);
static void testElementSetAttributeNode(void);
static void testElementRemoveAttributeNode (void);
static void testElementGetElementsByTagName(void);
static void testGetAttributeNS(void);
static void testElementSetAttributeNS (void);
static void testElementRemoveAttributeNS(void);
static void testElementGetAttributeNodeNS(void);
static void testElementSetAttributeNodeNS(void);
static void testElemenGetElementsByTagNameNS(void);
static void testElementHasAttribute(void);
static void testElementHasAttributeNS(void);
static void testElementFree(void);

static void testNNMapGetLength(void);
static void testNNMapGetNamedItem(void);
static void testNNMapGetItemByID(void);
static void testNNMapFree(void);

static void testGetNodeListByID(void);
static void testGetNodeListLength(void);
static void testNodeListFree(void);

static void testPrintXMLDoc(void);
static void testPrintNode(void);
static void testDocToString(void);
static void testDocToStringInBuffer(void);
static void testNodeToString(void);
static void testNodeToStringInBuffer(void);
static void testParseBuffer(void);
static void testLoadDoc(void);
static void testCloneDOMString(void);
static void testFreeDOMString(void);

int  xmlTest_PrintMsg(char *msg);
int  xmlTest_PrintErr(char *msg);

void*  xmlTest_Malloc(uint32_t size);
SYSTEM_STATUS  xmlTest_Free(void *ptr);

int  initXMLSuite(void);
int  termXMLSuite(void);
int32_t  Add_Systemutil_XML_TestCases(CU_pSuite pSuite);
    
int systemxml_test_main(void);

/******************************************************************************/
/************************* Function Definitions *******************************/
/******************************************************************************/


/*********************** Utility Test Functions *******************************/

void* xmlTest_Malloc(uint32_t size)
{
    uint32_t i = 0U;
    if (size > 4096U)
    {
        size /= i;  /* Core dump here to analyse the Call Stack */
    }
    return MEMMAN_API_AllocStaticP(xml_mempool_handle, size);
}


SYSTEM_STATUS xmlTest_Free(void *ptr)
{
    int i = 0;
    if (ptr == NULL)
    {
        ptr =(void *)(i/ i);  /* Core dump here to analyse the Call Stack */
    }
    return MEMMAN_API_FreeStaticP(xml_mempool_handle, ptr);
}


int xmlTest_PrintMsg(char *msg)
{
    DIAG_DECLARE_FUNCTION("xmlTest_PrintMsg");
    DIAG_LOG_INFO(xml_segment_id, ("%s", msg));
    return 0;
}


int xmlTest_PrintErr(char *msg)
{
    DIAG_DECLARE_FUNCTION("xmlTest_PrintErr");
    DIAG_LOG_ERROR(xml_segment_id, ("%s", msg));
    return 0;
}


/************************** CUnit Test Functions *******************************/

int initXMLSuite(void)
{
    SYSTEM_STATUS status;
    uint32_t traceSettings;

    DIAG_DECLARE_FUNCTION("initXMLSuite");


    /* Init DIAG and create client segment */
    DIAG_LOG_Init();
    DIAG_LOG_RegisterTraceSegment(XML_TRACE_SEGMENT_NAME, strlen(XML_TRACE_SEGMENT_NAME), NULL, &xml_segment_id);
    DIAG_LOG_FormatTraceSegment(xml_segment_id, "", "", " %f@%l");
    
    traceSettings =  (uint32_t) DIAG_CMN_TRACE_FN_ENTRY | 
                     (uint32_t) DIAG_CMN_TRACE_FN_EXIT  | 
                     (uint32_t) DIAG_CMN_TRACE_RETURN   |
                     (uint32_t) DIAG_CMN_TRACE_PARAMS   | 
                     (uint32_t) DIAG_CMN_TRACE_INFO     | 
                     (uint32_t) DIAG_CMN_TRACE_WARN     | 
                     (uint32_t) DIAG_CMN_TRACE_ERROR    | 
                     (uint32_t) DIAG_CMN_TRACE_FATAL;

    status = DIAG_LOG_SetTraceSettings(xml_segment_id, traceSettings);
    if(XML_SYSTEM_STATUS_SUCCESS == status)
    {
        DIAG_LOG_INFO(xml_segment_id, ("Log diagnostics initialized successfully... [XML Trace Segment ID: %d]", xml_segment_id));
    }
    else
    {
        DIAG_LOG_ERROR(xml_segment_id, ("Failed to initialize Log diagnostics...[status:%d]", status));
    }


    /* Init MEMMAN and create client pool */
    MEMMAN_API_Init();
    status = MEMMAN_API_MemoryPoolCreateFixedSizeP(&xml_mempool_handle, "SysXML", NULL, 4096U);
    if(MEMMAN_API_STATUS_OK == status)
    {
        DIAG_LOG_INFO(xml_segment_id, ("Memory Pool Created successfully... [XML Memory pool handle: %d]", xml_mempool_handle));
    }
    else
    {
        DIAG_LOG_ERROR(xml_segment_id, ("\r\nSysXML:LOG: Failed to create XML Memory Pool... [status:%d]\r\n", status));
    }


    /* Create SYSTEMUTIL context */
    status = SYSTEMUTIL_CTX_ContextCreate(&xml_context_handle, xmlTest_Malloc, xmlTest_Free, xmlTest_PrintMsg, xmlTest_PrintErr);
    if(SYSTEMUTIL_STATUS_OK == status)
    {
        DIAG_LOG_INFO(xml_segment_id, ("Created System Context successfully... [XML Context handle: %d]", xml_context_handle));
    }
    else
    {
        DIAG_LOG_ERROR(xml_segment_id, ("Failed to create XML's System Context...[status:%d]", status));
    }    

    return XML_SYSTEM_STATUS_SUCCESS;
}


int termXMLSuite(void)
{
     /* Stop Log diagnostics settings */
     DIAG_LOG_Term();

     /* Stop Memory pool settings */     
     MEMMAN_API_Term();

     return XML_SYSTEM_STATUS_SUCCESS;
}


void dispXMLNodeAttributes(SYSTEMUTIL_XML_Node_t nodePtr)
{
    DIAG_DECLARE_FUNCTION("dispXMLNodeAttributes"); 
    
    if(nodePtr != NULL)
    {
        DIAG_LOG_INFO(xml_segment_id, 
            ("\r\nnodeName:%s\r\nnodeValue:%s\r\nnodeType:%d\r\nnamespaceURI:%s\r\nprefix:%s\r\nlocalName:%s\r\nbool:%d",
            nodePtr->nodeName, nodePtr->nodeValue,  nodePtr->nodeType,  nodePtr->namespaceURI,  nodePtr->prefix, 
            nodePtr->localName, nodePtr->readOnly));        
    }
}


void InitTestSettings(void)
{   
    SYSTEM_STATUS l_status = SYSTEMUTIL_STATUS_OK;
    DOMString l_doc_str = NULL;
    
    DIAG_DECLARE_FUNCTION("InitTestSettings");
    
#if LOAD_XML_DOC_FROM_FILE      /* Load XML Doc information from a file */
    
    l_status = SYSTEMUTIL_XML_LoadDocument("./xml_document.xml", &g_doc, xml_context_handle);
    
    if(SYSTEMUTIL_STATUS_OK != l_status)
    {
        DIAG_LOG_ERROR(xml_segment_id, ("Failed to load the XML Document... %d!!!", l_status));    
        DIAG_LOG_INFO(xml_segment_id, 
            ("Usage: An xml document named 'xml_document' should be present at path /NDS/bin/ for parsing..."));    
    }
    else
    {
        DIAG_LOG_INFO(xml_segment_id, ("Successfully loaded the XML Document...%s", "./xml_document.xml"));    
        l_doc_str = SYSTEMUTIL_XML_DocumenttoString(g_doc, xml_context_handle);
        if(NULL != l_doc_str)
        {            
            sleep(2U);
            DIAG_LOG_INFO(xml_segment_id, ("Successfully loaded XML Doc from File...\r\n%s\r\n", l_doc_str));    
        }
    }

#else       /* Load XML Doc information from a Buffer */
    SYSTEMUTIL_XML_Element_t l_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Node_t l_node = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_XML_Node_t l_txt = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    char l_argName[10];
    char l_argValue[10];
    char l_buff[512];
    char l_actionName[] = "actionName";
    char l_servType[] = "servType";      
    int i;

    sprintf(l_buff, "<u:%s xmlns:u=\"%s\">\r\n</u:%s>", l_actionName, l_servType, l_actionName );

    l_status = SYSTEMUTIL_XML_ParseBuffer( (uint8_t *)l_buff, &g_doc, xml_context_handle );

    if((SYSTEMUTIL_STATUS_OK == l_status) && (NULL != g_doc))
    {
        for( i = 0; i< NODE_NB; i++)
        {
            sprintf( l_argName, "argName%d", i);
            sprintf( l_argValue, "argValue%d", i);

            DIAG_LOG_INFO(xml_segment_id, ("Creating node element: %s - %s\r\n%s", l_argName, l_argValue));    
            
            l_node = SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)g_doc );
            CU_ASSERT_PTR_NOT_NULL(l_node);

            l_status = SYSTEMUTIL_XML_Document_createElement( g_doc, (uint8_t *)l_argName, &l_element );
            CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, l_status);

            l_status = SYSTEMUTIL_XML_Document_createTextNode( g_doc, (uint8_t *)l_argValue, &l_txt );
            CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, l_status);

            l_status = SYSTEMUTIL_XML_Node_appendChild ((SYSTEMUTIL_XML_Node_t)l_element, l_txt);
            CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, l_status);

            l_status = SYSTEMUTIL_XML_Node_appendChild (l_node, (SYSTEMUTIL_XML_Node_t)l_element);
            CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, l_status);
        }

        g_element = l_element;
        
        l_doc_str = SYSTEMUTIL_XML_DocumenttoString(g_doc, xml_context_handle);
        if(NULL != l_doc_str)
        {            
            sleep(4U);
            DIAG_LOG_INFO(xml_segment_id, ("Successfully loaded XML Doc from buffer...\r\n%s\r\n", l_doc_str));    
        }
        else
        {   
            DIAG_LOG_ERROR(xml_segment_id, ("Failed to load the XML Document from buffer..."));    
        }            
     }
#endif

    /* Test displaying the result */
    //DIAG_LOG_INFO(xml_segment_id, ("Printing XML Doc:\r\n%s", SYSTEMUTIL_XML_PrintDocument(g_doc)));
    //DIAG_LOG_INFO(xml_segment_id, ("Printing Parsed XML Doc:\r\n"));
    //dispXMLdoc(g_doc);
    

}

int32_t Add_Systemutil_XML_TestCases(CU_pSuite pSuite)
{
    int test_status = XML_SYSTEM_STATUS_FAILURE;

    do 
    {
        /* General API Interfaces test */
        if (NULL == CU_add_test(pSuite, "InitTestSettings(): Initialize test testings...", InitTestSettings))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "SYSTEMUTIL_XML_Init(): Test Single API Instance", testSingleXMLInit))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "SYSTEMUTIL_XML_Init(): Test Multiple API Instance", testMultipleXMLInit))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "SYSTEMUTIL_XML_Term(): Test Single API Instance", testSingleXMLTerm))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "SYSTEMUTIL_XML_Term(): Test Multiple API Instance", testMultipleXMLTerm))
        {
            break;
        }

        /* NODE API Interface test */
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_getNodeName()", testGetNodeName))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_getNodeValue()", testGetNodeValue))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_setNodeValue()", testSetNodeValue))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_getNodeType()", testGetNodeType))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_getParentNode()", testGetParentNode))
        {
            break;
        }
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_getChildNodes()", testGetChildNodes))
        {
            break;
        }        
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_getFirstChild()", testGetFirstChild))
        {
            break;
        }        
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_getLastChild()", testGetLastChild))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_getPreviousSibling()", testGetPrevSibling))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_getNextSibling()", testGetNextSibling))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_getAttributes()", testGetAttributes))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_getOwnerDocument()", testGetOwnerDocument))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_getNamespaceURI()", testGetNamespaceURI))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_getPrefix()", testGetNodePrefix))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_getLocalName()", testGetLocalName))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_insertBefore()", testNodeInsertBefore))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_replaceChild()", testNodeReplaceChild))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_removeChild()", testNodeRemoveChild))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_appendChild()", testNodeAppendChild))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_hasChildNodes()", testNodeHasChildNodes))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_cloneNode()", testCloneNode))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_hasAttributes()", testNodeHasAttributes))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Node_free()", testNodeFree))
        {
            break;
        }       

        /* Attribute API Interface test */
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Attr_free()", testAttributeFree))
        {
            break;
        }       

        /* Document API Interface test */
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Document_init()", testDocInit))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Document_createDocument()", testCreateDoc))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Document_createElement()", testDocCreateElement))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Document_createTextNode()", testDocCreateTextNode))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Document_createAttribute()", testDocCreateAttribute))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Document_getElementsByTagName()", testGetElementsByTagName ))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Document_createElementNS()", testCreateElementNS))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Document_createAttributeNS()", testCreateAttributeNS ))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Document_getElementsByTagNameNS()", testGetElementsByTagNameNS))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Document_getElementById()", testGetElementByID))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Document_free()", testDocFree))
        {
            break;
        }       
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Document_importNode()", testDocImportNode))
        {
            break;
        }       

        /* Element API Interfaces */
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Element_init()", testElementInit))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Element_getTagName()", testElementGetTagName))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Element_getAttribute()", testElementGetAttribute))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Element_setAttribute()", testElementSetAttribute))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Element_removeAttribute()", testElementRemoveAttribute ))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Element_getAttributeNode()", testElementGetAttributeNode ))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Element_setAttributeNode()", testElementSetAttributeNode))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Element_removeAttributeNode()", testElementRemoveAttributeNode ))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Element_getElementsByTagName()", testElementGetElementsByTagName))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Element_getAttributeNS()", testGetAttributeNS))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Element_setAttributeNS()", testElementSetAttributeNS ))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Element_removeAttributeNS", testElementRemoveAttributeNS))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Element_getAttributeNodeNS()", testElementGetAttributeNodeNS))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Element_setAttributeNodeNS()", testElementSetAttributeNodeNS))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Element_getElementsByTagNameNS()", testElemenGetElementsByTagNameNS))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Element_hasAttribute()", testElementHasAttribute ))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Element_hasAttributeNS()", testElementHasAttributeNS))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_Element_free()", testElementFree ))
        {
            break;
        } 

        /* NamedNodeMap API Interfaces */
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_NamedNodeMap_getLength()", testNNMapGetLength ))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_NamedNodeMap_getNamedItem()", testNNMapGetNamedItem ))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_NamedNodeMap_item()", testNNMapGetItemByID))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_NamedNodeMap_free()", testNNMapFree))
        {
            break;
        } 

        /* NodeList API Interfaces */
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_NodeList_item()", testGetNodeListByID))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_NodeList_length()", testGetNodeListLength ))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_NodeList_free()",  testNodeListFree))
        {
            break;
        } 

        /* XML Non DOM Standard Interfaces */
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_PrintDocument()", testPrintXMLDoc))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_PrintNode()", testPrintNode))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_DocumenttoString()", testDocToString))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_DocumenttoStringInBuffer()", testDocToStringInBuffer))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_NodetoString()", testNodeToString))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_NodetoStringInBuffer()", testNodeToStringInBuffer))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_ParseBuffer()", testParseBuffer))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_LoadDocument()", testLoadDoc))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_CloneDOMString()", testCloneDOMString))
        {
            break;
        } 
        if (NULL == CU_add_test(pSuite, "Testing API SYSTEMUTIL_XML_FreeDOMString()", testFreeDOMString))
        {
            break;
        } 

        test_status = XML_SYSTEM_STATUS_SUCCESS;
        
    }while(0);


    if(XML_SYSTEM_STATUS_FAILURE == test_status)
    {
        CU_cleanup_registry();
    }

    return (int32_t) CU_get_error(); 
}


/*** Test Case Definitions ***/

static void testFreeDOMString(void)
{
    DIAG_DECLARE_FUNCTION("testFreeDOMString");

    SYSTEMUTIL_XML_FreeDOMString(NULL, xml_context_handle);
    CU_PASS("testFreeDOMString with 'bufPtr' as NULL");
    DIAG_LOG_INFO(xml_segment_id, (" testFreeDOMString with 'bufPtr' as NULL: Success "));    

    SYSTEMUTIL_XML_FreeDOMString(NULL, NULL);
    CU_PASS("testFreeDOMString with incorrect Systemutil CTX");
    DIAG_LOG_INFO(xml_segment_id, (" testFreeDOMString with incorrect Systemutil CTX: Success "));    
}

static void testCloneDOMString(void)
{
    DIAG_DECLARE_FUNCTION("testCloneDOMString");

    CU_ASSERT_EQUAL(NULL, SYSTEMUTIL_XML_CloneDOMString(NULL, xml_context_handle));
    DIAG_LOG_INFO(xml_segment_id, (" testCloneDOMString with 'srcStr' as NULL: Success "));        

    CU_ASSERT_EQUAL(NULL, SYSTEMUTIL_XML_CloneDOMString(NULL, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testCloneDOMString with incorrect Systemutil CTX: Success "));        

}

static void testLoadDoc(void)
{
    uint8_t * xmlFile;
    SYSTEMUTIL_XML_Document_t docPtr = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    
    DIAG_DECLARE_FUNCTION("testLoadDoc");

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, SYSTEMUTIL_XML_LoadDocument(NULL, &docPtr, xml_context_handle));
    DIAG_LOG_INFO(xml_segment_id, (" testLoadDoc with 'filePtr' as NULL: Success "));        

#if LOAD_XML_DOC_FROM_FILE
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, SYSTEMUTIL_XML_LoadDocument("./xml_document.xml", NULL, xml_context_handle));
    DIAG_LOG_INFO(xml_segment_id, (" testLoadDoc with 'docPtr' as NULL: Success "));        

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, SYSTEMUTIL_XML_LoadDocument("./xml_document.xml", &docPtr, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testLoadDoc with 'CTX' as NULL: Success "));        
#endif

}

static void testParseBuffer(void)
{    
    uint8_t *buffer;
    SYSTEMUTIL_XML_Document_t docPtr = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
    
    DIAG_DECLARE_FUNCTION("testParseBuffer");
    
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, SYSTEMUTIL_XML_ParseBuffer(NULL, &docPtr, xml_context_handle));
    DIAG_LOG_INFO(xml_segment_id, (" testParseBuffer with 'bufferPtr' as NULL: Success "));           
}

static void testNodeToStringInBuffer(void)
{    
    SYSTEMUTIL_XML_NODE_OPAQUE_TYPE l_doc;
    
    DIAG_DECLARE_FUNCTION("testNodeToStringInBuffer");

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_FAILED, 
        SYSTEMUTIL_XML_NodetoStringInBuffer(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, NULL, 0U));
    DIAG_LOG_INFO(xml_segment_id, (" testNodeToStringInBuffer with 'docPtr' as NULL: Success "));        

}

static void testNodeToString(void)
{    
    SYSTEMUTIL_XML_DOCUMENT_OPAQUE_TYPE l_doc;
    
    DIAG_DECLARE_FUNCTION("testNodeToString");

    CU_ASSERT_EQUAL(NULL, SYSTEMUTIL_XML_NodetoString(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, xml_context_handle));
    DIAG_LOG_INFO(xml_segment_id, (" testNodeToString with 'nodePtr' as NULL: Success "));        

    CU_ASSERT_EQUAL(NULL, SYSTEMUTIL_XML_NodetoString(&l_doc, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testNodeToString with 'ctx' as NULL: Success "));           
}

static void testDocToStringInBuffer(void)
{
    SYSTEMUTIL_XML_DOCUMENT_OPAQUE_TYPE l_doc;
    
    DIAG_DECLARE_FUNCTION("testDocToStringInBuffer");

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_FAILED, 
        SYSTEMUTIL_XML_DocumenttoStringInBuffer(SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE, NULL, 0U));
    DIAG_LOG_INFO(xml_segment_id, (" testDocToStringInBuffer with 'docPtr' as NULL: Success "));        


    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_FAILED, 
        SYSTEMUTIL_XML_DocumenttoStringInBuffer(&l_doc, NULL, 0U));
    DIAG_LOG_INFO(xml_segment_id, (" testDocToStringInBuffer with 'buffPtr' as NULL: Success "));        
    
}

static void testDocToString(void)
{     
    DIAG_DECLARE_FUNCTION("testDocToString");

    CU_ASSERT_EQUAL(NULL, SYSTEMUTIL_XML_DocumenttoString(SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE, xml_context_handle));
    DIAG_LOG_INFO(xml_segment_id, (" testDocToString with 'docPtr' as NULL: Success "));    

    CU_ASSERT_EQUAL(NULL, SYSTEMUTIL_XML_DocumenttoString(SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testDocToString with 'Systemutil context' as NULL : Success "));    
}

static void testPrintNode(void)
{   
    DIAG_DECLARE_FUNCTION("testPrintNode");

    CU_ASSERT_EQUAL(NULL, SYSTEMUTIL_XML_PrintNode(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE));
    DIAG_LOG_INFO(xml_segment_id, (" testPrintNode with 'nodePtr' as NULL: Success "));    
    
}

static void testPrintXMLDoc(void)
{
    DIAG_DECLARE_FUNCTION("testPrintXMLDoc");

    CU_ASSERT_EQUAL(NULL, SYSTEMUTIL_XML_PrintDocument(SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE));   
    DIAG_LOG_INFO(xml_segment_id, (" testPrintXMLDoc with 'docPtr' as NULL: Success "));    
}

static void testNodeListFree(void)
{
    DIAG_DECLARE_FUNCTION("testNodeListFree");

    SYSTEMUTIL_XML_NodeList_free(SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE);
    CU_PASS("testNodeListFree");
    DIAG_LOG_INFO(xml_segment_id, (" testNodeListFree with 'nListPtr' as NULL: Success "));    
}

static void testGetNodeListLength(void)
{        
    DIAG_DECLARE_FUNCTION("testGetNodeListLength");

    CU_ASSERT_EQUAL(0U, SYSTEMUTIL_XML_NodeList_length(SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE));

    DIAG_LOG_INFO(xml_segment_id, (" testGetNodeListLength with 'nListPtr' as NULL: Success "));    
}

static void testGetNodeListByID(void)
{   
    SYSTEMUTIL_XML_NODELIST_OPAQUE_TYPE nList;
        
    DIAG_DECLARE_FUNCTION("testGetNodeListByID");

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_NodeList_item(SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE, 0U));
    DIAG_LOG_INFO(xml_segment_id, (" testGetNodeListByID with 'nList' as NULL: Success "));    
}

static void testNNMapFree(void)
{    
    DIAG_DECLARE_FUNCTION("testNNMapFree");

    SYSTEMUTIL_XML_NamedNodeMap_free(SYSTEMUTIL_XML_NODEMAP_ILLEGAL_VALUE);
    CU_PASS("testNNMapFree");
    DIAG_LOG_INFO(xml_segment_id, (" testNNMapFree with 'nnMapPtr' as NULL: Success "));    

}

static void testNNMapGetItemByID(void)
{    
    SYSTEMUTIL_XML_NAMEDNODEMAP_OPAQUE_TYPE nnMap;
    
    DIAG_DECLARE_FUNCTION("testNNMapGetItemByID");

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_NamedNodeMap_item(SYSTEMUTIL_XML_NODEMAP_ILLEGAL_VALUE, 0U));
    DIAG_LOG_INFO(xml_segment_id, (" testNNMapGetItemByID with 'nnMapPtr' as NULL: Success "));    
}

static void testNNMapGetNamedItem(void)
{
    SYSTEMUTIL_XML_NAMEDNODEMAP_OPAQUE_TYPE nnMap;
    
    DIAG_DECLARE_FUNCTION("testNNMapGetNamedItem");

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_NamedNodeMap_getNamedItem(SYSTEMUTIL_XML_NODEMAP_ILLEGAL_VALUE, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testNNMapGetNamedItem with 'nnMapPtr' as NULL: Success "));    

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_NamedNodeMap_getNamedItem(&nnMap, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testNNMapGetNamedItem with 'nameTag' as NULL: Success "));    
    
}

static void testNNMapGetLength(void)
{
    DIAG_DECLARE_FUNCTION("testNNMapGetLength");

    CU_ASSERT_EQUAL(0U, SYSTEMUTIL_XML_NamedNodeMap_getLength(SYSTEMUTIL_XML_NODEMAP_ILLEGAL_VALUE));
    DIAG_LOG_INFO(xml_segment_id, (" testNNMapGetLength with 'nnMapPtr' as NULL: Success "));    
}

static void testElementFree(void)
{
    DIAG_DECLARE_FUNCTION("testElementFree");

    SYSTEMUTIL_XML_Element_free(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE);   
    CU_PASS("testElementFree");
    DIAG_LOG_INFO(xml_segment_id, (" testElementFreewith with 'elementPtr' as NULL: Success "));    

}

static void testElementHasAttributeNS(void)
{    
    bool l_bool;
    DOMString localName = "localName";
    DOMString namespaceUri = "namespaceUri";
    
    DIAG_DECLARE_FUNCTION("testElementHasAttributeNS");

    l_bool = true;
    CU_ASSERT_EQUAL( SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_hasAttributeNS(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE, NULL, NULL, &l_bool));
    CU_ASSERT_EQUAL (false, l_bool);

    DIAG_LOG_INFO(xml_segment_id, (" testElementHasAttributeNS with 'elementPtr' as NULL: Success "));   

    CU_ASSERT_EQUAL( SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_hasAttributeNS(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE, NULL, NULL, NULL));    
    DIAG_LOG_INFO(xml_segment_id, (" testElementHasAttributeNS with 'boolPtr' as NULL: Success "));   

    CU_ASSERT_EQUAL( SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_hasAttributeNS(g_element, NULL, localName, NULL));    
    DIAG_LOG_INFO(xml_segment_id, (" testElementHasAttributeNS with 'namespaceUri' as NULL: Success "));   

    CU_ASSERT_EQUAL( SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_hasAttributeNS(g_element, namespaceUri, NULL, NULL));    
    DIAG_LOG_INFO(xml_segment_id, (" testElementHasAttributeNS with 'localName' as NULL: Success "));   
}

static void testElementHasAttribute(void)
{
    bool l_bool;
    
    DIAG_DECLARE_FUNCTION("testElementHasAttribute");

    l_bool = true;
    CU_ASSERT_EQUAL( SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_hasAttribute(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE, NULL, &l_bool));    
    CU_ASSERT_EQUAL (false, l_bool);
    DIAG_LOG_INFO(xml_segment_id, (" testElementHasAttribute with 'elementPtr' as NULL: Success "));   

    CU_ASSERT_EQUAL( SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_hasAttribute(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE, NULL, NULL));    
    DIAG_LOG_INFO(xml_segment_id, (" testElementHasAttribute with 'boolPtr' as NULL: Success "));   


    l_bool = true;
    CU_ASSERT_EQUAL( SYSTEMUTIL_STATUS_OK, SYSTEMUTIL_XML_Element_hasAttribute(g_element, NULL, &l_bool));    
    CU_ASSERT_EQUAL (false, l_bool);
    DIAG_LOG_INFO(xml_segment_id, (" testElementHasAttribute with 'name' as NULL: Success "));   
}

static void testElemenGetElementsByTagNameNS(void)
{
    DOMString localName = "localName";
    DOMString namespaceUri = "namespaceUri";

    DIAG_DECLARE_FUNCTION("testElemenGetElementsByTagNameNS");

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Element_getElementsByTagNameNS(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE, NULL, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElemenGetElementsByTagNameNS with 'elementPtr' as NULL: Success "));   


    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Element_getElementsByTagNameNS(g_element, NULL, localName));
    DIAG_LOG_INFO(xml_segment_id, (" testElemenGetElementsByTagNameNS with 'namespaceUri' as NULL: Success "));   


    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Element_getElementsByTagNameNS(g_element, namespaceUri, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElemenGetElementsByTagNameNS with 'localName' as NULL: Success "));   
}

static void testElementSetAttributeNodeNS(void)
{
    SYSTEMUTIL_XML_ATTR_OPAQUE_TYPE newAttr;
    SYSTEMUTIL_XML_ELEMENT_OPAQUE_TYPE l_element;
    SYSTEMUTIL_XML_Attr_t l_attr = SYSTEMUTIL_XML_ATTR_ILLEGAL_VALUE;

    DIAG_DECLARE_FUNCTION("testElementSetAttributeNodeNS");

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_setAttributeNodeNS(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE, &l_element, &l_attr));
    DIAG_LOG_INFO(xml_segment_id, (" testElementSetAttributeNodeNS with 'elementPtr' as NULL: Success "));   

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_setAttributeNodeNS(&l_element, &newAttr, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElementSetAttributeNodeNS with 'rtAttr' as NULL: Success "));   


    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_setAttributeNodeNS(g_element, NULL, &l_attr));
    DIAG_LOG_INFO(xml_segment_id, (" testElementSetAttributeNodeNS with 'newAttr' as NULL: Success "));   
}

static void testElementGetAttributeNodeNS(void)
{
    DOMString localName = "localName";
    DOMString namespaceUri = "namespaceUri";

    DIAG_DECLARE_FUNCTION("testElementGetAttributeNodeNS");

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_ATTR_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Element_getAttributeNodeNS(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE, NULL, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElementGetAttributeNodeNS with 'elementPtr' as NULL: Success "));   


    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_ATTR_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Element_getAttributeNodeNS(g_element, NULL, localName));
    DIAG_LOG_INFO(xml_segment_id, (" testElementGetAttributeNodeNS with 'namespaceUri' as NULL: Success "));   


    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_ATTR_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Element_getAttributeNodeNS(g_element, namespaceUri, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElementGetAttributeNodeNS with 'localName' as NULL: Success "));   
}

static void testElementRemoveAttributeNS(void)
{
    DOMString localName = "localName";
    DOMString namespaceUri = "namespaceUri";
    
    DIAG_DECLARE_FUNCTION("testElementRemoveAttributeNS");

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_removeAttributeNS(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE, NULL, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElementRemoveAttributeNS with 'elementPtr' as NULL: Success "));   


    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_removeAttributeNS(g_element, NULL, localName));
    DIAG_LOG_INFO(xml_segment_id, (" testElementRemoveAttributeNS with 'namespaceUri' as NULL: Success "));   


    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_removeAttributeNS(g_element, namespaceUri, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElementRemoveAttributeNS with 'localName' as NULL: Success "));    
}

static void testElementSetAttributeNS(void)
{   
    DOMString qualifiedName = "qualifiedName";
    DOMString namespaceUri = "namespaceUri";
    DOMString l_value = "value";
    
    DIAG_DECLARE_FUNCTION("testElementSetAttributeNS");

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_setAttributeNS(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE, NULL, NULL, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElementSetAttributeNS with 'elementPtr' as NULL: Success "));   


    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_setAttributeNS(g_element, NULL, qualifiedName, l_value));
    DIAG_LOG_INFO(xml_segment_id, (" testElementSetAttributeNS with 'namespaceUri' as NULL: Success "));   


    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_setAttributeNS(g_element, namespaceUri, NULL, l_value));
    DIAG_LOG_INFO(xml_segment_id, (" testElementSetAttributeNS with 'qualifiedName' as NULL: Success "));   

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_setAttributeNS(g_element, namespaceUri, qualifiedName, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElementSetAttributeNS with 'value' as NULL: Success "));   

}

static void testGetAttributeNS(void)
{
    DOMString localName = "localName";
    DOMString namespaceUri = "namespaceUri";
    
    DIAG_DECLARE_FUNCTION("testGetAttributeNS");

    CU_ASSERT_EQUAL(NULL, SYSTEMUTIL_XML_Element_getAttributeNS(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE, NULL, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testGetAttributeNS with 'elementPtr' as NULL: Success "));   


    CU_ASSERT_EQUAL(NULL, SYSTEMUTIL_XML_Element_getAttributeNS(g_element, NULL, localName));
    DIAG_LOG_INFO(xml_segment_id, (" testGetAttributeNS with 'namespaceUri' as NULL: Success "));   


    CU_ASSERT_EQUAL(NULL, SYSTEMUTIL_XML_Element_getAttributeNS(g_element, namespaceUri, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testGetAttributeNS with 'localName' as NULL: Success "));    
}

static void testElementGetElementsByTagName(void)
{
    DIAG_DECLARE_FUNCTION("testElementGetElementsByTagName");

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Element_getElementsByTagName(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElementGetElementsByTagName with 'elementPtr' as NULL: Success "));   

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Element_getElementsByTagName(g_element, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElementGetElementsByTagName with 'name' as NULL: Success "));   
}

static void testElementRemoveAttributeNode(void)
{
    SYSTEMUTIL_XML_ATTR_OPAQUE_TYPE oldAttr;
    SYSTEMUTIL_XML_ELEMENT_OPAQUE_TYPE l_element;
    SYSTEMUTIL_XML_Attr_t l_attr = SYSTEMUTIL_XML_ATTR_ILLEGAL_VALUE;
    
    DIAG_DECLARE_FUNCTION("testElementRemoveAttributeNode");

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_removeAttributeNode(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE, &oldAttr, &l_attr));
    DIAG_LOG_INFO(xml_segment_id, (" testElementRemoveAttributeNode with 'elementPtr' as NULL: Success "));   

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_removeAttributeNode(&l_element, &oldAttr, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElementRemoveAttributeNode with 'rtAttr' as NULL: Success "));   

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_removeAttributeNode(g_element, NULL, &l_attr));
    DIAG_LOG_INFO(xml_segment_id, (" testElementRemoveAttributeNode with 'oldAttr' as NULL: Success "));      
}

static void testElementSetAttributeNode(void)
{
    SYSTEMUTIL_XML_ATTR_OPAQUE_TYPE newAttr;
    SYSTEMUTIL_XML_ELEMENT_OPAQUE_TYPE l_element;
    SYSTEMUTIL_XML_Attr_t l_attr = SYSTEMUTIL_XML_ATTR_ILLEGAL_VALUE;
    
    DIAG_DECLARE_FUNCTION("testElementSetAttributeNode");

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_setAttributeNode(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE, &newAttr, &l_attr));
    DIAG_LOG_INFO(xml_segment_id, (" testElementSetAttributeNode with 'elementPtr' as NULL: Success "));   

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_setAttributeNode(&l_element, &newAttr, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElementSetAttributeNode with 'rtAttr' as NULL: Success "));   

    
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_setAttributeNode(g_element, NULL, &l_attr));
    DIAG_LOG_INFO(xml_segment_id, (" testElementSetAttributeNode with 'rtAttr' as NULL: Success "));   
}

static void testElementGetAttributeNode(void)
{
    SYSTEMUTIL_XML_ELEMENT_OPAQUE_TYPE l_element;
    
    DIAG_DECLARE_FUNCTION("testElementGetAttributeNode");

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_ATTR_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Element_getAttributeNode(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElementGetAttributeNode with 'elementPtr' as NULL: Success "));   
    
    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_ATTR_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Element_getAttributeNode(g_element, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElementGetAttributeNode with 'name' as NULL: Success "));   
}

static void testElementRemoveAttribute(void)
{
    DIAG_DECLARE_FUNCTION("testElementRemoveAttribute");

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_removeAttribute(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElementRemoveAttribute with 'elementPtr' as NULL: Success "));   


    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_removeAttribute(g_element, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElementRemoveAttribute with 'name' as NULL: Success "));   
}

static void testElementSetAttribute(void)
{
    DOMString tagName, tagVal;
    DIAG_DECLARE_FUNCTION("testElementSetAttribute");

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_setAttribute(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE, NULL, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElementSetAttribute with 'elementPtr' as NULL: Success "));   

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_setAttribute(g_element, NULL, tagVal));
    DIAG_LOG_INFO(xml_segment_id, (" testElementSetAttribute with 'tagName' as NULL: Success "));   

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Element_setAttribute(g_element, tagName, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElementSetAttribute with 'tagValue' as NULL: Success "));   
}

static void testElementGetAttribute(void)
{
    DIAG_DECLARE_FUNCTION("testElementGetAttribute");

    CU_ASSERT_EQUAL(NULL, SYSTEMUTIL_XML_Element_getAttribute(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElementGetAttribute with 'elementPtr' as NULL: Success "));   

    CU_ASSERT_EQUAL(NULL, SYSTEMUTIL_XML_Element_getAttribute(g_element, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testElementGetAttribute with 'tagName' as NULL: Success "));   
}

static void testElementGetTagName(void)
{
    DIAG_DECLARE_FUNCTION("testElementGetTagName"); 

    CU_ASSERT_EQUAL(NULL, SYSTEMUTIL_XML_Element_getTagName(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE));
    DIAG_LOG_INFO(xml_segment_id, (" testElementGetTagName with 'elementPtr' as NULL: Success "));        
}

static void testElementInit(void)
{   
    DIAG_DECLARE_FUNCTION("testElementInit"); 

    SYSTEMUTIL_XML_Element_init(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE);
    CU_PASS("testElementInit");
    DIAG_LOG_INFO(xml_segment_id, (" testElementInit with 'elementPtr' as NULL: Success "));    
}

static void testDocImportNode(void)
{   
    SYSTEMUTIL_XML_Node_t l_node = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
        
    DIAG_DECLARE_FUNCTION("testDocImportNode");    

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Document_importNode(SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE, SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, true, &l_node));
    DIAG_LOG_INFO(xml_segment_id, (" testDocImportNode with 'docPtr' as NULL: Success "));    

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Document_importNode(g_doc, SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, true, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testDocImportNode with 'rtNode' as NULL: Success "));       

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Document_importNode(g_doc, SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, true, &l_node));
    DIAG_LOG_INFO(xml_segment_id, (" testDocImportNode with 'importNode' as NULL: Success "));       
}

static void testDocFree(void)
{   
    DIAG_DECLARE_FUNCTION("testDocFree");    

    SYSTEMUTIL_XML_Document_free(SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE);    
    CU_PASS("testDocFree");
    DIAG_LOG_INFO(xml_segment_id, (" testDocFree with 'docPtr' as NULL: Success "));    
}

static void testGetElementByID(void)
{   
    DOMString tagID = "tagID" ;
    
    DIAG_DECLARE_FUNCTION("testGetElementByID");    

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Document_getElementById(SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE, tagID));
    DIAG_LOG_INFO(xml_segment_id, (" testGetElementByID with 'docPtr' as NULL: Success "));    

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Document_getElementById(g_doc, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testGetElementByID with 'tagID' as NULL: Success "));    
}

static void testGetElementsByTagNameNS(void)
{
    DOMString namespaceUri = "namespaceUri";
    DOMString localname = "localname";
    
    DIAG_DECLARE_FUNCTION("testGetElementsByTagNameNS");    

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Document_getElementsByTagNameNS(SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE, namespaceUri, localname));
    DIAG_LOG_INFO(xml_segment_id, (" testGetElementsByTagNameNS with 'docPtr' as NULL: Success "));    

    
    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Document_getElementsByTagNameNS(g_doc, NULL, localname));
    DIAG_LOG_INFO(xml_segment_id, (" testGetElementsByTagNameNS with 'namespaceUri' as NULL: Success "));    

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Document_getElementsByTagNameNS(g_doc, namespaceUri, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testGetElementsByTagNameNS with 'localname' as NULL: Success "));       
}

static void testCreateAttributeNS(void)
{   
    DOMString namespaceUri = "namespaceUri";
    DOMString qualifiedName = "qualifiedName";
    SYSTEMUTIL_XML_Attr_t l_attr = SYSTEMUTIL_XML_ATTR_ILLEGAL_VALUE;
    
    DIAG_DECLARE_FUNCTION("testCreateAttributeNS");

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Document_createAttributeNS(SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE, namespaceUri, qualifiedName, &l_attr));
    DIAG_LOG_INFO(xml_segment_id, (" testCreateAttributeNS with 'docPtr' as NULL: Success "));    

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Document_createAttributeNS(g_doc, namespaceUri, qualifiedName, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testCreateAttributeNS with 'attrNode' as NULL: Success "));    

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Document_createAttributeNS(g_doc, NULL, qualifiedName, &l_attr));
    DIAG_LOG_INFO(xml_segment_id, (" testCreateAttributeNS with 'namespaceUri' as NULL: Success "));    

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Document_createAttributeNS(g_doc, namespaceUri, NULL, &l_attr));
    DIAG_LOG_INFO(xml_segment_id, (" testCreateAttributeNS with 'qualifiedName' as NULL: Success "));    
}

static void testCreateElementNS(void)
{   
    DOMString namespaceUri = "namespaceUri";
    DOMString qualifiedName = "qualifiedName";
    SYSTEMUTIL_XML_DOCUMENT_OPAQUE_TYPE l_doc;
    SYSTEMUTIL_XML_Element_t l_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
        
    DIAG_DECLARE_FUNCTION("testCreateElementNS");

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Document_createElementNS(SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE, namespaceUri, qualifiedName, &l_element));
    DIAG_LOG_INFO(xml_segment_id, (" testCreateElementNS with 'docPtr' as NULL: Success "));    


    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Document_createElementNS(g_doc, namespaceUri, qualifiedName, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testCreateElementNS with 'retElement' as NULL: Success "));    


    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Document_createElementNS(g_doc, NULL, qualifiedName, &l_element));
    DIAG_LOG_INFO(xml_segment_id, (" testCreateElementNS with 'namespaceUri' as NULL: Success "));    


    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Document_createElementNS(g_doc, namespaceUri, NULL, &l_element));
    DIAG_LOG_INFO(xml_segment_id, (" testCreateElementNS with 'qualifiedName' as NULL: Success "));    
}



static void testGetElementsByTagName(void)
{
    SYSTEMUTIL_XML_NodeList_t l_elements = SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE;
    DOMString tagName = "TagName";
    
    DIAG_DECLARE_FUNCTION("testGetElementsByTagName");

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Document_getElementsByTagName(SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE, tagName));
    DIAG_LOG_INFO(xml_segment_id, (" testGetElementsByTagName with 'docPtr' as NULL: Success "));    

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Document_getElementsByTagName(g_doc, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testGetElementsByTagName with 'tagName' as NULL: Success "));    
}

static void testDocCreateAttribute(void)
{
    uint8_t * tagName = "AttributeName";    
    SYSTEMUTIL_XML_Attr_t l_attr = SYSTEMUTIL_XML_ATTR_ILLEGAL_VALUE;
    
    DIAG_DECLARE_FUNCTION("testDocCreateAttribute");

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Document_createAttribute(SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE, tagName, &l_attr));
    DIAG_LOG_INFO(xml_segment_id, (" testDocCreateAttribute with 'docPtr' as NULL: Success "));    

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Document_createAttribute(g_doc, tagName, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testDocCreateAttribute with 'attrNode' as NULL: Success "));    

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Document_createAttribute(g_doc, NULL, &l_attr));
    DIAG_LOG_INFO(xml_segment_id, (" testDocCreateAttribute with 'tagName' as NULL: Success "));    
}


static void testDocCreateTextNode(void)
{
    DOMString tagName = "textNode";
    SYSTEMUTIL_XML_Node_t l_node = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    
    DIAG_DECLARE_FUNCTION("testDocCreateTextNode");

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Document_createTextNode(SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE, tagName, &l_node));
    DIAG_LOG_INFO(xml_segment_id, (" testDocCreateTextNode with 'docPtr' as NULL: Success "));    


    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Document_createTextNode(g_doc, tagName, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testDocCreateTextNode with 'textNode' as NULL: Success "));    


    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Document_createTextNode(g_doc, NULL, &l_node));
    DIAG_LOG_INFO(xml_segment_id, (" testDocCreateTextNode with 'tagName' as NULL: Success "));    
}

static void testDocCreateElement(void)
{
    DOMString tagName = "tagName";
    SYSTEMUTIL_XML_Element_t l_element = SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE;
    
    DIAG_DECLARE_FUNCTION("testDocCreateElement");

    CU_ASSERT_EQUAL( SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Document_createElement(SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE, NULL, &l_element));
    DIAG_LOG_INFO(xml_segment_id, (" testDocCreateElement with 'docPtr' as NULL: Success "));    


    CU_ASSERT_EQUAL( SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Document_createElement(g_doc, tagName, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testDocCreateElement with 'retElement' as NULL: Success "));    


    CU_ASSERT_EQUAL( SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Document_createElement(g_doc, NULL, &l_element));
    DIAG_LOG_INFO(xml_segment_id, (" testDocCreateElement with 'tagName' as NULL: Success "));    
}

static void testCreateDoc(void)
{
    DIAG_DECLARE_FUNCTION("testCreateDoc");

    CU_ASSERT_EQUAL( SYSTEMUTIL_STATUS_INVALID_PARAMETER, SYSTEMUTIL_XML_Document_createDocument(NULL, xml_context_handle));
    DIAG_LOG_INFO(xml_segment_id, (" testCreateDoc with 'docPtr' as NULL: Success "));    
    
    CU_ASSERT_EQUAL( SYSTEMUTIL_STATUS_INVALID_PARAMETER, SYSTEMUTIL_XML_Document_createDocument(&g_doc, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testCreateDoc with Context param 'ctx' as NULL: Success "));    
}

static void testDocInit(void)
{
    DIAG_DECLARE_FUNCTION("testDocInit");

    SYSTEMUTIL_XML_Document_init(SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE);
    CU_PASS("testDocInit");
    DIAG_LOG_INFO(xml_segment_id, (" testDocInit with 'docPtr' as NULL: Success "));    
}

static void testAttributeFree(void)
{
    DIAG_DECLARE_FUNCTION("testAttributeFree");

    SYSTEMUTIL_XML_Attr_free(SYSTEMUTIL_XML_ATTR_ILLEGAL_VALUE);
    CU_PASS("testAttributeFree");
    DIAG_LOG_INFO(xml_segment_id, (" testAttributeFree with 'nodeptr' as NULL: Success "));    
    
}


static void testNodeFree(void)
{
    DIAG_DECLARE_FUNCTION("testNodeFree");

    SYSTEMUTIL_XML_Node_free(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE);
    CU_PASS("testNodeFree");
    DIAG_LOG_INFO(xml_segment_id, (" testNodeFree with 'nodeptr' as NULL: Success "));    
}

static void testNodeHasAttributes(void)
{
    bool l_bool;
    SYSTEMUTIL_XML_NODE_OPAQUE_TYPE  nodeList;   

    DIAG_DECLARE_FUNCTION("testNodeHasAttributes");

    l_bool = true;
    CU_ASSERT_EQUAL( SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Node_hasAttributes(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, &l_bool));
    CU_ASSERT_EQUAL (false, l_bool);
    DIAG_LOG_INFO(xml_segment_id, (" testNodeHasAttributes with 'nodeptr' as NULL: Success "));    


    CU_ASSERT_EQUAL( SYSTEMUTIL_STATUS_INVALID_PARAMETER, SYSTEMUTIL_XML_Node_hasAttributes(&nodeList, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testNodeHasAttributes with 'hasAttributesPtr' as NULL: Success "));        

}

static void testCloneNode(void)
{
    SYSTEMUTIL_CTX_Context ctx = NULL;
    SYSTEMUTIL_XML_NODE_OPAQUE_TYPE  nodePtr;   
    
    DIAG_DECLARE_FUNCTION("testCloneNode");

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Node_cloneNode(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, true, xml_context_handle));
    DIAG_LOG_INFO(xml_segment_id, (" testCloneNode with 'nodeptr' as NULL: Success "));    


    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Node_cloneNode(&nodePtr, true, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testCloneNode with Context param 'ctx' as NULL: Success "));    

    nodePtr.ctx = NULL;
    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Node_cloneNode(&nodePtr, true, xml_context_handle));
    DIAG_LOG_INFO(xml_segment_id, (" testCloneNode with Context param 'nodeptr->ctx' as NULL: Success "));    
}

static void testNodeHasChildNodes(void)
{    
    bool l_bool;
    SYSTEMUTIL_XML_NODE_OPAQUE_TYPE  nodePtr;   
    
    DIAG_DECLARE_FUNCTION("testNodeHasChildNodes");

    l_bool = true;
    CU_ASSERT_EQUAL( SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Node_hasChildNodes(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, &l_bool));
    CU_ASSERT_EQUAL (false, l_bool);
    DIAG_LOG_INFO(xml_segment_id, (" testNodeHasChildNodes with 'nodeptr' as NULL: Success "));    

    CU_ASSERT_EQUAL( SYSTEMUTIL_STATUS_INVALID_PARAMETER, SYSTEMUTIL_XML_Node_hasChildNodes(&nodePtr, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testNodeHasChildNodes with 'hasChildPtr' as NULL: Success "));        
    
}

static void testNodeAppendChild(void)
{
    SYSTEMUTIL_XML_NODE_OPAQUE_TYPE  nodeList;
    SYSTEMUTIL_XML_NODE_OPAQUE_TYPE  newChild;
    
    DIAG_DECLARE_FUNCTION("testNodeAppendChild");

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Node_appendChild(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, &newChild));
    DIAG_LOG_INFO(xml_segment_id, (" testNodeAppendChild with 'nodeptr' as NULL: Success "));    

}

static void testNodeRemoveChild(void)
{
    SYSTEMUTIL_XML_NODE_OPAQUE_TYPE  nodeList;
    SYSTEMUTIL_XML_NODE_OPAQUE_TYPE  oldChild;
    SYSTEMUTIL_XML_Node_t returnNode = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;

    DIAG_DECLARE_FUNCTION("testNodeRemoveChild");

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Node_removeChild(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, &oldChild, &returnNode));
    DIAG_LOG_INFO(xml_segment_id, (" testNodeRemoveChild with 'nodeptr' as NULL: Success "));    
}

static void testNodeReplaceChild(void)
{
    SYSTEMUTIL_XML_NODE_OPAQUE_TYPE  nodeList;
    SYSTEMUTIL_XML_NODE_OPAQUE_TYPE  newChild;
    SYSTEMUTIL_XML_NODE_OPAQUE_TYPE  oldChild;
    SYSTEMUTIL_XML_Node_t returnNode = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    
    DIAG_DECLARE_FUNCTION("testNodeReplaceChild");

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Node_replaceChild(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, &newChild, &oldChild, &returnNode));
    DIAG_LOG_INFO(xml_segment_id, (" testNodeReplaceChild with 'nodeptr' as NULL: Success "));    


    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
            SYSTEMUTIL_XML_Node_replaceChild((&(g_doc->n)), SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, &oldChild, &returnNode));
    DIAG_LOG_INFO(xml_segment_id, (" testNodeReplaceChild with 'newChildPtr' as NULL: Success "));        

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
            SYSTEMUTIL_XML_Node_replaceChild((&(g_doc->n)), &newChild, SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, &returnNode));
    DIAG_LOG_INFO(xml_segment_id, (" testNodeReplaceChild with 'oldChildPtr' as NULL: Success "));        
}

static void testNodeInsertBefore(void)
{
    SYSTEMUTIL_XML_NODE_OPAQUE_TYPE  nodeList;
    SYSTEMUTIL_XML_NODE_OPAQUE_TYPE  newChild;
    SYSTEMUTIL_XML_NODE_OPAQUE_TYPE  refChild;

    DIAG_DECLARE_FUNCTION("testNodeInsertBefore");

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Node_insertBefore(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, &newChild, &refChild));
    DIAG_LOG_INFO(xml_segment_id, (" testNodeInsertBefore with 'nodeptr' as NULL: Success "));    

    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, 
        SYSTEMUTIL_XML_Node_insertBefore((&(g_doc->n)), SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, &refChild));
    DIAG_LOG_INFO(xml_segment_id, (" testNodeInsertBefore with 'newChild' as NULL: Success "));    
}

static void testGetLocalName(void)
{
    DIAG_DECLARE_FUNCTION("testGetLocalName");

    CU_ASSERT_EQUAL(NULL, SYSTEMUTIL_XML_Node_getLocalName(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE));
    DIAG_LOG_INFO(xml_segment_id, (" testGetLocalName with Invalid Function arguments: Success "));    
}

static void testGetNodePrefix(void)
{
    DIAG_DECLARE_FUNCTION("testGetNodePrefix");

    CU_ASSERT_EQUAL(NULL, SYSTEMUTIL_XML_Node_getPrefix(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE));
    DIAG_LOG_INFO(xml_segment_id, (" testGetNodePrefix with Invalid Function arguments: Success "));    
}

static void testGetNamespaceURI(void)
{
    DIAG_DECLARE_FUNCTION("testGetNamespaceURI");

    CU_ASSERT_EQUAL(NULL, SYSTEMUTIL_XML_Node_getNamespaceURI(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE));
    DIAG_LOG_INFO(xml_segment_id, (" testGetNamespaceURI with Invalid Function arguments: Success "));    
}

static void testGetOwnerDocument(void)
{
    DIAG_DECLARE_FUNCTION("testGetOwnerDocument");

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE, SYSTEMUTIL_XML_Node_getOwnerDocument(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE));
    DIAG_LOG_INFO(xml_segment_id, (" testGetOwnerDocument with Invalid Function arguments: Success "));    
}

static void testGetAttributes(void)
{
    DIAG_DECLARE_FUNCTION("testGetAttributes");

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODEMAP_ILLEGAL_VALUE, SYSTEMUTIL_XML_Node_getAttributes(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE));
    DIAG_LOG_INFO(xml_segment_id, (" testGetAttributes with Invalid Function arguments: Success "));
}

static void testGetNextSibling(void)
{   
    DIAG_DECLARE_FUNCTION("testGetNextSibling");

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, SYSTEMUTIL_XML_Node_getNextSibling(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE));
    DIAG_LOG_INFO(xml_segment_id, (" testGetNextSibling with Invalid Function arguments: Success "));
}

static void testGetPrevSibling(void)
{
    DIAG_DECLARE_FUNCTION("testGetPrevSibling");

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, SYSTEMUTIL_XML_Node_getPreviousSibling(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE));
    DIAG_LOG_INFO(xml_segment_id, (" testGetPrevSibling with Invalid Function arguments: Success "));
}

static void testGetLastChild(void)
{
    DIAG_DECLARE_FUNCTION("testGetLastChild");

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, SYSTEMUTIL_XML_Node_getLastChild(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE));
    DIAG_LOG_INFO(xml_segment_id, (" testGetLastChild with Invalid Function arguments: Success "));
}

static void testGetFirstChild(void)
{
    DIAG_DECLARE_FUNCTION("testGetFirstChild");

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, SYSTEMUTIL_XML_Node_getFirstChild(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE));
    DIAG_LOG_INFO(xml_segment_id, (" testGetFirstChild with Invalid Function arguments: Success "));
}

static void testGetChildNodes(void)
{
    DIAG_DECLARE_FUNCTION("testGetChildNodes");

    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE, 
        SYSTEMUTIL_XML_Node_getChildNodes(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE));
    DIAG_LOG_INFO(xml_segment_id, (" testGetChildNodes with Invalid Function arguments: Success "));   
}

static void testGetParentNode(void)
{
    SYSTEMUTIL_XML_Node_t l_parentNode = SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE;
    
    DIAG_DECLARE_FUNCTION("testGetParentNode");
    
    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, SYSTEMUTIL_XML_Node_getParentNode(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE));
    DIAG_LOG_INFO(xml_segment_id, (" testGetParentNode with Invalid Function arguments: Success "));

    /* Parent node of a 'doc' node will be NULL */
    l_parentNode = SYSTEMUTIL_XML_Node_getParentNode(&(g_doc->n));
    CU_ASSERT_EQUAL(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, l_parentNode);
}

static void testGetNodeType(void)
{
    SYSTEMUTIL_XML_NODE_TYPE node_type = eINVALID_NODE;
    
    DIAG_DECLARE_FUNCTION("testGetNodeType");
    
    CU_ASSERT_EQUAL(eINVALID_NODE , SYSTEMUTIL_XML_Node_getNodeType(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE));
    DIAG_LOG_INFO(xml_segment_id, (" testGetNodeType with Invalid Function arguments: Success "));

    node_type = SYSTEMUTIL_XML_Node_getNodeType(&(g_doc->n));
    CU_ASSERT_NOT_EQUAL(eINVALID_NODE, node_type);
    DIAG_LOG_INFO(xml_segment_id, (" Functional test for testGetNodeType(): [%d]", node_type));
}

static void testSetNodeValue(void)
{
    SYSTEMUTIL_XML_NODE_OPAQUE_TYPE xml_node;
    char temp_variable;

    DIAG_DECLARE_FUNCTION("testSetNodeValue");
    
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_PARAMETER, SYSTEMUTIL_XML_Node_setNodeValue(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE, NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testSetNodeValue with 'nodeptr'argument as NULL: Success "));

    xml_node.ctx = NULL;
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_NULL_POINTER, SYSTEMUTIL_XML_Node_setNodeValue(&xml_node,NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testSetNodeValue with Systemutil Context param as NULL: Success "));

    xml_node.ctx = & temp_variable;
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_INVALID_OBJECT, SYSTEMUTIL_XML_Node_setNodeValue(&xml_node,NULL));
    DIAG_LOG_INFO(xml_segment_id, (" testSetNodeValue with Incorrect Systemutil Context: Success "));
}

static void testGetNodeValue(void)
{
    SYSTEM_STATUS status, l_status;
    DOMString l_nodeval = NULL;
    
    DIAG_DECLARE_FUNCTION("testGetNodeName");

    /* Invalid Function Arguments */
    CU_ASSERT_EQUAL(NULL, SYSTEMUTIL_XML_Node_getNodeValue(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE));
    DIAG_LOG_INFO(xml_segment_id, (" testGetNodeValue with Invalid arguments: Success "));
}

static void testGetNodeName(void)
{
    SYSTEM_STATUS status, l_status;
    DOMString l_nodename = NULL;
    
    DIAG_DECLARE_FUNCTION("testGetNodeName");

    /* Invalid Function Arguments */
    CU_ASSERT_EQUAL(NULL, SYSTEMUTIL_XML_Node_getNodeName(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE));
    DIAG_LOG_INFO(xml_segment_id, (" Test with Invalid Function arguments: Success "));

    l_nodename = SYSTEMUTIL_XML_Node_getNodeName(&(g_doc->n));
    CU_ASSERT_NOT_EQUAL(NULL, l_nodename);
    DIAG_LOG_INFO(xml_segment_id, (" Functional test for testGetNodeName(): [%s]", l_nodename));
}

static void testSingleXMLInit(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("testSingleXMLInit");
    
    status = SYSTEMUTIL_XML_Init();
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, status);

    /* Cleanup */
    SYSTEMUTIL_XML_Term();
    
    DIAG_LOG_INFO(xml_segment_id, (" Test Result: Success "));
    
    return;    
}

static void testMultipleXMLInit(void)
{
    int loop_index = 0;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("testMultipleXMLInit");
    
    for (loop_index = 0; loop_index < 100; loop_index++)
    {
        status = SYSTEMUTIL_XML_Init();
        CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, status);
    }    

    /* Cleanup */
    for (loop_index = 0; loop_index < 100; loop_index++)
    {
        SYSTEMUTIL_XML_Term();
    }    

    DIAG_LOG_INFO(xml_segment_id, (" Test Result: Success "));
    
    return;    
}

static void testSingleXMLTerm(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("testSingleXMLTerm");
    
    /* Initializations */
    SYSTEMUTIL_XML_Init();

    /* Cleanup */
    status = SYSTEMUTIL_XML_Term();
    CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, status);

    DIAG_LOG_INFO(xml_segment_id, (" Test Result: Success "));
    
    return;    
}

static void testMultipleXMLTerm(void)
{
    int loop_index = 0;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("testMultipleXMLTerm");
    
    /* Initialize once */
    SYSTEMUTIL_XML_Init();

    /* Terminate multiple times : 100 */
    for (loop_index = 0; loop_index < 100; loop_index++)
    {
        status = SYSTEMUTIL_XML_Term();
        CU_ASSERT_EQUAL(SYSTEMUTIL_STATUS_OK, status);
    }    

    DIAG_LOG_INFO(xml_segment_id, (" Test Result: Success "));
    
    return;    
}


/* Systemutil XML Test: Main Function */
int systemxml_test_main(void)
{
    int cu_error_status = -1;
    CU_pSuite pSuite = NULL;

    DIAG_DECLARE_FUNCTION("systemxml_test_main");  
    
    do
    {
        /* initialize the CUnit test registry */
        if (CUE_SUCCESS != CU_initialize_registry())
        {                    
            cu_error_status = CU_get_error();          

            DIAG_LOG_ERROR(xml_segment_id, ("Failed at CU_initialize_registry() [error: %d]", cu_error_status));    
            break;
        }

        /* add a suite to the registry */
        pSuite = CU_add_suite("SYSTEMUTIL XML Test Suite", initXMLSuite, termXMLSuite);
        if (NULL == pSuite)
        {        
            CU_cleanup_registry();
            cu_error_status = CU_get_error();

            DIAG_LOG_ERROR(xml_segment_id, ("Failed at CU_add_suite() [error: %d]", cu_error_status));                
            break;
        }
      
        /* add dlist tests to the suite */
        if (CUE_SUCCESS != Add_Systemutil_XML_TestCases(pSuite))
        {
            cu_error_status = CU_get_error();

            DIAG_LOG_ERROR(xml_segment_id, ("Failed at Add_Systemutil_XML_TestCases() [error: %d]", cu_error_status));    
            break;
        }

        DIAG_LOG_INFO(xml_segment_id, ("Successfully initialized CUnit settings..."));        
        
#ifdef CUNIT_USE_BASIC
        CU_basic_run_tests();
#else   /* CUNIT_USE_BASIC */

        CU_automated_run_tests();
        CU_list_tests_to_file();
        CU_cleanup_registry();

#endif  /* CUNIT_USE_BASIC */

        cu_error_status = CU_get_error();

    } while(0);

    return cu_error_status ;
}


