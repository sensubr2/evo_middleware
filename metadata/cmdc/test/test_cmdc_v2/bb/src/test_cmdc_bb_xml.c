/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */


#include "cmdc_api.h"
#include "cmdc_property.h"

#include "systemconfig.h"
#include "systemutil_xml.h"

#include "test_cmdc_bb_common.h"

#include "test_cmdc_bb_xml.h"

#include "test_cmdc_bb_mappings.h"


#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>


SYSTEMUTIL_CTX_Context cmdc_test_ctx = NULL;


bool isSysUtilXMLInitialized = false;

static void* test_cmdc_xml_CtxMalloc(uint32_t size);

static int test_cmdc_xml_getSubElement( const char *element_name,
                   SYSTEMUTIL_XML_Node_t node,
                   SYSTEMUTIL_XML_Node_t * out );

static DOMString test_cmdc_xml_getElementValue( SYSTEMUTIL_XML_Node_t node );

static SYSTEM_STATUS test_cmdc_xml_toInteger64(DOMString    prop_toint,
                                      xuint64_t     *int_out);


uint8_t ** test_cmdc_StrTok(uint8_t *str,   uint8_t delim ,  uint32_t *num_values)
{
    uint8_t  **token_string   = NULL;
    uint8_t  *lPvalue 	 = NULL;
    uint32_t loop_var 	 = 0;	
    uint32_t relative_start   = 0U;
    uint32_t relative_end     = 0U;
    uint32_t length_of_string = 0U; 
    uint32_t lLastWordFlag	 = 0U;		

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_StrTok"));

    if((!str) )
    {
        CMDC_TEST_ERROR(("test_cmdc_StrTok passing wrong values\n"));
        *num_values = 0;
        return NULL;
    }
    relative_start = (uint32_t)str; 
    lPvalue = (uint8_t *)strchr((const char *)str, delim);
    relative_end = (uint32_t)lPvalue;
    for(loop_var = 0U; lPvalue; lPvalue = (uint8_t *)strchr((const char *)lPvalue + 1, delim), loop_var++ )
    {
        lLastWordFlag = 1U;
        CMDC_TEST_ERROR(("the loop_var -> %d -> %s\n", loop_var, lPvalue));
        token_string =  realloc(token_string, ((loop_var + 2) * sizeof(uint8_t *)));
        if(!token_string)
        {
            CMDC_TEST_ERROR(("Memory failure\n"));
            *num_values = 0;
            return NULL;
        }

        length_of_string = (uint32_t)(lPvalue - relative_start);

        token_string[loop_var] = (uint8_t *)malloc(length_of_string + 1);
        if(!token_string[loop_var])
        {
            CMDC_TEST_ERROR(("Memory failure\n"));
            *num_values = 0;
            return NULL;
        }
        memcpy(token_string[loop_var],(lPvalue - length_of_string), length_of_string);
        token_string[loop_var][length_of_string] = '\0';
        relative_start = (uint32_t)lPvalue + 1; 

    }
    /* last one */
    if(relative_start && lLastWordFlag )
    {
        token_string[loop_var] = malloc(strlen((char *)relative_start) + 1);
        CMDC_TEST_ERROR(("the last -> %s\n",relative_start));
        strcpy((char *)token_string[loop_var], (char *)relative_start);
        CMDC_TEST_ERROR(("%d  %s\n",loop_var,token_string[loop_var]));
        loop_var++;
    }
    /*Only one word without comma*/
    if( !(loop_var) )
    {
        token_string = malloc( sizeof(uint8_t *));
        token_string[loop_var] =  malloc(strlen((char *)relative_start) + 1);
        strcpy((char *)token_string[loop_var], (char *)relative_start);
        CMDC_TEST_ERROR(("%d  %s\n",loop_var,token_string[loop_var]));
        loop_var++;
    }
    *num_values = loop_var;

    return token_string;
}

static int test_cmdc_xml_getSubElement( const char *element_name,
                   SYSTEMUTIL_XML_Node_t node,
                   SYSTEMUTIL_XML_Node_t * out )
{

    const DOMString NodeName = NULL;
    int found = 0;

    SYSTEMUTIL_XML_Node_t child = ( SYSTEMUTIL_XML_Node_t ) SYSTEMUTIL_XML_Node_getFirstChild( node );

    ( *out ) = NULL;

    while( ( child != NULL ) && ( !found ) ) {

        switch ( SYSTEMUTIL_XML_Node_getNodeType( child ) ) {
            case eELEMENT_NODE:

                NodeName = SYSTEMUTIL_XML_Node_getNodeName( child );
                if( !strcmp( (char *) NodeName, element_name ) ) {
                    ( *out ) = child;
                    found = 1;
                    return found;
                }
                break;

            default:
                break;
        }

        child = ( SYSTEMUTIL_XML_Node_t ) SYSTEMUTIL_XML_Node_getNextSibling( child );
    }

    return found;
}

static DOMString test_cmdc_xml_getElementValue( SYSTEMUTIL_XML_Node_t node )
{
    SYSTEMUTIL_XML_Node_t child = ( SYSTEMUTIL_XML_Node_t  ) SYSTEMUTIL_XML_Node_getFirstChild( node );
    const DOMString temp = NULL;

    if( ( child != 0 ) && ( SYSTEMUTIL_XML_Node_getNodeType( child ) == eTEXT_NODE ) ) {
        temp = SYSTEMUTIL_XML_Node_getNodeValue( child );
        return SYSTEMUTIL_XML_CloneDOMString( temp, cmdc_test_ctx );
    } else {
        return NULL;
    }
}



/**********************************************************************************
                                PUBLIC FUNCTIONS DEFINITIONS
**********************************************************************************/
/**
* @brief Open XML file of the object type and obtain a handle for property retreivals.
*
* @param[in] object_type		The object type.
* @param[out] xml_handle		The handle to the xml file.
*
* @retval	0 if the xml file was opened.
*            -1 otherwise.
*/
SYSTEM_STATUS test_cmdc_xml_OpenXML(uint32_t	object_type,
                          TEST_CMDC_XML_HANDLE *xml_handle)
{
	SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    SYSTEMUTIL_XML_Document_t cmdc_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;    
	uint8_t* obj_tag;
	SYSTEMUTIL_XML_NodeList_t obj_list;
    
    CMDC_TEST_DECLARE_FUNC("test_cmdc_xml_OpenXML");
    
	do
    {
        /*Check whether XML is already intialised or not. If not, intialize the XML*/
    	if(!isSysUtilXMLInitialized)
        {
        	status = SYSTEMUTIL_XML_Init();
        	CU_ASSERT_EQUAL(status,SYSTEMUTIL_STATUS_OK);
        	if(SYSTEMUTIL_STATUS_OK != status)
            {
            	CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : SYSTEMUTIL_XML_Init failed\n"));
            	break;
            }
        	else	        
            {
            	CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : SYSTEMUTIL_XML_Init passed\n"));
            	isSysUtilXMLInitialized = true;
            }
        }
        
        /*Copy the XML file content to a buffer*/
    	status = test_cmdc_GetXMLDoc(object_type,&cmdc_doc);
    	CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
    	if(TEST_CMDC_STATUS_OK != status)
        {
        	CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : test_cmdc_GetXMLDoc failed"));
        	break;
        }
    	status = test_cmdc_GetXMLTag(object_type,&obj_tag);
    	if(TEST_CMDC_STATUS_OK != status)
        {
        	CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : test_cmdc_GetXMLTag failed"));
        	break;
        }
    	obj_list = SYSTEMUTIL_XML_Document_getElementsByTagName(cmdc_doc,(DOMString)obj_tag);
    	if(NULL == obj_list)
        {        
        	CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : SYSTEMUTIL_XML_Document_getElementsByTagName failed"));
        	break;
        }
		*xml_handle = (TEST_CMDC_XML_HANDLE_STRUCT*)malloc(sizeof(TEST_CMDC_XML_HANDLE_STRUCT));
        
    	(*xml_handle)->object_type = object_type;
    	(*xml_handle)->obj_list = obj_list;
    	(*xml_handle)->doc = cmdc_doc;
    }while(0);
    
    CMDC_TEST_FUNC_EXIT(0);
	return status;
}
/**********************************************************************************
                              STATIC  FUNCTIONS DEFINITIONS
**********************************************************************************/
static void* test_cmdc_xml_CtxMalloc(uint32_t size)
{
    return ((void *)malloc(size));
}

static SYSTEM_STATUS test_cmdc_xml_CtxFree(void *ptr)
{
    free(ptr);
    return TEST_CMDC_STATUS_OK;
}

static SYSTEM_STATUS test_cmdc_xml_CtxPrintMsg(uint8_t *msg)
{
    CMDC_TEST_DECLARE_FUNC("test_cmdc_xml_CtxPrintMsg");

    CMDC_TEST_DEBUG(("TEST_CMDC_BB_XML : CtxPrintMsg : %s", msg));
    CMDC_TEST_FUNC_EXIT(0);
    return TEST_CMDC_STATUS_OK;
}

static SYSTEM_STATUS test_cmdc_xml_CtxPrintError(uint8_t *err_msg)
{
    CMDC_TEST_DECLARE_FUNC("test_cmdc_xml_CtxPrintError");

    CMDC_TEST_DEBUG(("TEST_CMDC_BB_XML : CtxPrintError : %s", err_msg));
    CMDC_TEST_FUNC_EXIT(0);
    return TEST_CMDC_STATUS_OK;
}

SYSTEM_STATUS test_cmdc_GetXMLDoc(uint32_t object_type,SYSTEMUTIL_XML_Document_t *cmdc_doc)
{
	SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
	TEST_CMDC_OBJECT_MAP *obj_map; 
	uint8_t *xml_file_name = NULL;
    #if 0
	uint32_t xml_file_des = -1;
	ssize_t read_ret = -1;
	struct stat xml_stat;
	uint8_t *xml_buf;
	uint32_t xml_buf_hdl;    
    #endif
    
    CMDC_TEST_DECLARE_FUNC("test_cmdc_GetXMLDoc");
    
	do
    {
    	status = test_cmdc_map_GetObjectMap(object_type,&obj_map);
    	CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
    	if(TEST_CMDC_STATUS_OK != status)
        {
        	CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : test_cmdc_map_GetObjectMap failed"));
        	break;
        }
    	xml_file_name = obj_map->xml_file;		
        #if 0
    	xml_file_des = open((char*)xml_file_name,O_RDONLY);
    	if(-1 == xml_file_des)
        {
        	CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : XML File Open Failed"));
        	break;        
        }
    	xml_buf_hdl = fstat(xml_file_des,&xml_stat);
    	if(0 > xml_buf_hdl)
        {
        	CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : fstat() for XML_File Failed"));
        	break;                    
        }
    	xml_buf = (uint8_t *)malloc(xml_stat.st_size*sizeof(uint8_t));
    	if(NULL == xml_buf)
        {
        	CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : malloc for XML Buffer Failed"));
        	break;
        }
    	read_ret = read(xml_file_des,(void *)xml_buf,xml_stat.st_size);
    	if(0 > read_ret)
        {
        	CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : Reading of XML File Content to CMDC test buffer is Failed"));
        	break;        
        }
    	status = SYSTEMUTIL_CTX_ContextCreate((SYSTEMUTIL_CTX_Context *)&cmdc_test_ctx,
                                        (SYSTEMUTIL_CTX_AllocMemFunc)test_cmdc_xml_CtxMalloc,
                                        (SYSTEMUTIL_CTX_FreeMemFunc)test_cmdc_xml_CtxFree,
                                        (SYSTEMUTIL_CTX_PrintMsgFunc)test_cmdc_xml_CtxPrintMsg,
                                        (SYSTEMUTIL_CTX_PrintErrFunc)test_cmdc_xml_CtxPrintError);
        
    	CU_ASSERT_EQUAL(status,SYSTEMUTIL_STATUS_OK);
    	if(SYSTEMUTIL_STATUS_OK != status)
        {
        	CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : SYSTEMUTIL_CTX_ContextCreate failed"));
        	break;
        }
    	status = SYSTEMUTIL_XML_ParseBuffer(xml_buf,cmdc_doc,cmdc_test_ctx);
    	CU_ASSERT_EQUAL(status,SYSTEMUTIL_STATUS_OK);
    	if(SYSTEMUTIL_STATUS_OK != status)
        {
        	CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : SYSTEMUTIL_XML_ParseBuffer failed"));
        	break;
        }
        if(NULL != xml_buf)
            free(xml_buf);
        #else
        status = SYSTEMUTIL_CTX_ContextCreate((SYSTEMUTIL_CTX_Context *)&cmdc_test_ctx,
                                        (SYSTEMUTIL_CTX_AllocMemFunc)test_cmdc_xml_CtxMalloc,
                                        (SYSTEMUTIL_CTX_FreeMemFunc)test_cmdc_xml_CtxFree,
                                        (SYSTEMUTIL_CTX_PrintMsgFunc)test_cmdc_xml_CtxPrintMsg,
                                        (SYSTEMUTIL_CTX_PrintErrFunc)test_cmdc_xml_CtxPrintError);
        
    	CU_ASSERT_EQUAL(status,SYSTEMUTIL_STATUS_OK);
    	if(SYSTEMUTIL_STATUS_OK != status)
        {
        	CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : SYSTEMUTIL_CTX_ContextCreate failed"));
        	break;
        }
        CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : SYSTEMUTIL_CTX_ContextCreate passed"));
        status = SYSTEMUTIL_XML_Document_createDocument(cmdc_doc,cmdc_test_ctx);        
    	if(SYSTEMUTIL_STATUS_OK != status)
        {
        	CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : SYSTEMUTIL_XML_Document_createDocument failed"));
        	break;
        }
        CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : SYSTEMUTIL_XML_Document_createDocument passed"));
    	status = SYSTEMUTIL_XML_LoadDocument(xml_file_name,cmdc_doc,cmdc_test_ctx);
    	CU_ASSERT_EQUAL(status,SYSTEMUTIL_STATUS_OK);
    	if(SYSTEMUTIL_STATUS_OK != status)
        {
        	CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : SYSTEMUTIL_XML_LoadDocument failed"));
        	break;
        }
        #endif
        
    	status = TEST_CMDC_STATUS_OK;
    }while(0);
    
    CMDC_TEST_FUNC_EXIT(0);
	return status;
}

SYSTEM_STATUS test_cmdc_GetXMLTag(uint32_t object_type,uint8_t **tag)
{
	SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
	TEST_CMDC_OBJECT_MAP *obj_map;
    
    CMDC_TEST_DECLARE_FUNC("test_cmdc_GetXMLTag");
    
	status = test_cmdc_map_GetObjectMap(object_type,&obj_map);
	CU_ASSERT_EQUAL(status,TEST_CMDC_STATUS_OK);
	if(TEST_CMDC_STATUS_OK != status)
    {
    	CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : test_cmdc_map_GetObjectMap failed"));
    }
	else
    {
    	*tag = obj_map->obj_tag;
    	status = TEST_CMDC_STATUS_OK;
    }
    
    CMDC_TEST_FUNC_EXIT(0);
	return status;
}


SYSTEM_STATUS test_cmdc_GetXMLTag_Unique_property(uint32_t    object_type,
                                                  uint8_t                  **tag)
{

    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    TEST_CMDC_OBJECT_MAP *obj_map;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_GetXMLTag_Unique_property");

    status = test_cmdc_map_GetObjectMap(object_type,&obj_map);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(TEST_CMDC_STATUS_OK != status)
    {
        CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : test_cmdc_map_GetObjectMap : Failed"));
    }
    else
    {
        *tag = obj_map->unique_prop.tag;
    }

    CMDC_TEST_FUNC_EXIT(0);
    return status;

}



SYSTEM_STATUS test_cmdc_xml_GetXMLObject(TEST_CMDC_XML_HANDLE     xml_handle,
                               uint8_t                  *prop_value,
                               TEST_CMDC_OBJECT_HANDLE    **xml_object)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    uint32_t object_type = 0;
    SYSTEMUTIL_XML_NodeList_t obj_list = NULL;
    uint32_t num_of_objects = 0;
    uint8_t *tag = NULL;
    SYSTEMUTIL_XML_Node_t current_content = NULL, element_handle = NULL;
    uint32_t i, status_get_element;
    DOMString uniq_prop = NULL;
    
    CMDC_TEST_DECLARE_FUNC("test_cmdc_xml_GetXMLObject");

    obj_list = (SYSTEMUTIL_XML_NodeList_t)((TEST_CMDC_XML_HANDLE)xml_handle->obj_list);

    object_type = (uint32_t)((TEST_CMDC_XML_HANDLE)xml_handle->object_type);

    num_of_objects = SYSTEMUTIL_XML_NodeList_length(obj_list);
    do
    {
        status = test_cmdc_GetXMLTag_Unique_property(object_type,&tag);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : test_cmdc_GetXMLTag_Unique_property Failed"));
            break;
        }
        for(i=0;i<num_of_objects;i++)
        {
            current_content = SYSTEMUTIL_XML_NodeList_item(obj_list, i);
            if(SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE == current_content)
            {
                CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : SYSTEMUTIL_XML_NodeList_item Failed"));
                break;
            }
            status_get_element = test_cmdc_xml_getSubElement((char*)tag, (SYSTEMUTIL_XML_Node_t)current_content, (SYSTEMUTIL_XML_Node_t*)&element_handle);
            CU_ASSERT_EQUAL(1, status_get_element);
            if(0 == status_get_element)
            {
                CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : test_cmdc_xml_getSubElement Failed"));
                break;
            }
            uniq_prop = test_cmdc_xml_getElementValue(element_handle);
            if(NULL == uniq_prop)
            {
                CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : test_cmdc_xml_getElementValue Failed"));
                break;
            }            
            if(0 == strcmp((char*)prop_value, (char*)uniq_prop))
            {            
                CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : Uniq Property Validation of Object of objectPassed"));
                *xml_object = (TEST_CMDC_OBJECT_HANDLE *)current_content ;            
                status = TEST_CMDC_STATUS_OK;
                break;
            }
        }
    }while(0);
    if(NULL != uniq_prop)
    {
         SYSTEMUTIL_XML_FreeDOMString(uniq_prop,cmdc_test_ctx);
    }
    CMDC_TEST_FUNC_EXIT(0);
    return status;
}




SYSTEM_STATUS test_cmdc_Get_property_propID(TEST_CMDC_OBJECT_HANDLE    xml_object,
                        uint32_t                 object_type,
                        uint32_t                 prop_id,
                        DOMString                *prop)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    TEST_CMDC_PROPERTY_MAP *prop_map = NULL;
    SYSTEMUTIL_XML_Node_t *element_handle = NULL;
    uint8_t *tag = NULL;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_Get_property_propID"));

    do
    {
        status = test_cmdc_map_GetPropertyMap(object_type,
                                              prop_id,
                                              &prop_map);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : test_cmdc_map_GetPropertyMap : Failed"));
            break;
        }
        
        tag = prop_map->tag;
        CMDC_TEST_DEBUG(("\ntest_cmdc_map_GetPropertyMap Passed Property Tag = %s\n",tag));
        
        status = test_cmdc_xml_getSubElement((char*)tag,(SYSTEMUTIL_XML_Node_t)xml_object, (SYSTEMUTIL_XML_Node_t *)&element_handle);
        CU_ASSERT_EQUAL(1, status);
        if(1 != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : test_cmdc_xml_getSubElement : Failed"));
            break;
        }        
        *prop = (DOMString)test_cmdc_xml_getElementValue((SYSTEMUTIL_XML_Node_t)element_handle);
        if(NULL == (*prop))
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : test_cmdc_xml_getElementValue Failed"));
            break;
        }        
        status = TEST_CMDC_STATUS_OK;
    }while(0);
    
    CMDC_TEST_FUNC_EXIT(0);
    return status;
}


SYSTEM_STATUS test_cmdc_xml_toInteger(DOMString    prop_toint,
                                      uint32_t     *int_out)
{

    *int_out = (uint32_t)atoi((char*)prop_toint);

    return TEST_CMDC_STATUS_OK;

}

static SYSTEM_STATUS test_cmdc_xml_toInteger64(DOMString    prop_toint,
                                      xuint64_t     *int_out)
{
    xuint64_t int64 = 0;
    sscanf((char*)prop_toint,"%lld",&int64);    
    *int_out = int64;
   
    return TEST_CMDC_STATUS_OK;

}


SYSTEM_STATUS test_cmdc_xml_GetInteger(TEST_CMDC_OBJECT_HANDLE    xml_object_int,
                             uint32_t                 object_type,
                             uint32_t                 numOfValues,
                             uint32_t                 prop_id_int,
                             uint32_t                *propertyArr)
{

    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    DOMString prop_int = NULL;
    uint8_t **exp_prop_string = NULL;
    uint32_t l_index = 0U;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_xml_GetInteger"));

    do
    {
        status = test_cmdc_Get_property_propID(xml_object_int, object_type,prop_id_int, &prop_int);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("test_cmdc_Get_property_propID Failed"));
            break;
        }        
        /*TODO:check for Enum type. */
        /*TODO: Define enum type and assign the enum type to all enum properties */
        status = test_cmdc_map_GetStringEnumMap(prop_id_int,(uint8_t *)prop_int, &propertyArr[0]);
        if(TEST_CMDC_STATUS_OK != status)
        {
            if(numOfValues > 1)
            {
                exp_prop_string = test_cmdc_StrTok((uint8_t *)prop_int, ',', &numOfValues);

                for(l_index =0U; l_index < numOfValues; l_index++)
                {
                    status = test_cmdc_xml_toInteger((DOMString)exp_prop_string[l_index], &propertyArr[l_index]);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                    if(TEST_CMDC_STATUS_OK != status)
                    {            
                        CMDC_TEST_ERROR(("test_cmdc_xml_toInteger Failed"));
                    }
                
                    CMDC_TEST_DEBUG(("XML String : %s\n", exp_prop_string[l_index])); 
                    CMDC_TEST_DEBUG(("XML Int : %d\n", propertyArr[l_index]));       
                }
            }
            else
            {
                status = test_cmdc_xml_toInteger(prop_int, &propertyArr[0]);
                CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                if(TEST_CMDC_STATUS_OK != status)
                {            
                    CMDC_TEST_ERROR(("test_cmdc_xml_toInteger Failed"));
                }

            }

            break;
        }
    }while(0);
    if(NULL != prop_int)
    {
        SYSTEMUTIL_XML_FreeDOMString(prop_int,cmdc_test_ctx);
    }
    CMDC_TEST_FUNC_EXIT(0);
    return status;
}
SYSTEM_STATUS test_cmdc_xml_GetInteger64(TEST_CMDC_OBJECT_HANDLE    xml_object_int,
                             uint32_t                 object_type,
                             uint32_t                 prop_id_int,
                             xuint64_t                *property)
{

    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    DOMString prop_int = NULL;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_xml_GetInteger"));

    do
    {
        status = test_cmdc_Get_property_propID(xml_object_int, object_type,prop_id_int, &prop_int);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : test_cmdc_Get_property_propID Failed"));
            break;
        }        
        status = test_cmdc_xml_toInteger64(prop_int,property);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : test_cmdc_xml_toInteger Failed"));
            break;
        }        
    }while(0);
    if(NULL != prop_int)
    {
        SYSTEMUTIL_XML_FreeDOMString(prop_int,cmdc_test_ctx);
    }
    CMDC_TEST_FUNC_EXIT(0);
    return status;
}


#if 0
SYSTEM_STATUS test_cmdc_xml_toString(DOMString              prop,
                                     uint8_t    **out_string)
{

    SYSTEM_STATUS ret_status = TEST_CMDC_STATUS_FAILED;
    SYSTEM_STATUS status;
    SYSTEMLANG_ISO639 sysLang = SYSTEMLANG_NONE;

    status = SYSTEMLANG_MapIso639((uint8_t *)"eng", &sysLang);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 : Failed"));
    }
    else
    {
    status=SYSTEMSTRING_CreateLong(prop,(uint16_t)strlen((char *)prop), SYSTEMSTRING_ENCODING_UTF8, sysLang, true, out_string);
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    ret_status = TEST_CMDC_STATUS_OK;
    }

    return ret_status;

}

#endif

SYSTEM_STATUS test_cmdc_xml_GetString(TEST_CMDC_OBJECT_HANDLE    xml_object_string,
                            uint32_t     object_type,
                            uint32_t                 prop_id_string,
                            uint8_t     **property)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    DOMString prop_string = NULL;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_xml_GetString"));
    
    status = test_cmdc_Get_property_propID(xml_object_string, object_type, prop_id_string, &prop_string);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
    if(TEST_CMDC_STATUS_OK != status)
    {
        CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : test_cmdc_Get_property_propID Failed"));
    }
    else
    { 
       *property = (uint8_t *)malloc((strlen((char *)prop_string) + 1)*sizeof(uint8_t));
       if(*property == NULL)
            CMDC_TEST_ERROR(("Property is NULL\n"));
       
       strcpy((char *)*property,(char *)prop_string);
    } 
    if(NULL != prop_string)
    {
        SYSTEMUTIL_XML_FreeDOMString(prop_string,cmdc_test_ctx);
    }
    CMDC_TEST_FUNC_EXIT(0);
    return status;
}



SYSTEM_STATUS test_cmdc_xml_toBool(DOMString                  prop_tobool,
                                   CMDC_API_Boolean_Type_t    *out_bool)
{
    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    
    if(0 == strcmp((char*)prop_tobool, (char*)"true"))
    {
        *out_bool = (CMDC_API_Boolean_Type_t)CMDC_API_BOOLEAN_TRUE;
        status = TEST_CMDC_STATUS_OK;
    }
    else if(0 == strcmp((char*)prop_tobool, (char*)"false"))
    {      
        *out_bool = (CMDC_API_Boolean_Type_t)CMDC_API_BOOLEAN_FALSE;        
        status = TEST_CMDC_STATUS_OK;
    }
    else if(0 == strcmp((char*)prop_tobool, (char*)"1"))        
    {
        *out_bool = (CMDC_API_Boolean_Type_t)CMDC_API_BOOLEAN_TRUE;
        status = TEST_CMDC_STATUS_OK;
    }
    else if(0 == strcmp((char*)prop_tobool, (char*)"0"))
    {      
        *out_bool = (CMDC_API_Boolean_Type_t)CMDC_API_BOOLEAN_FALSE;        
        status = TEST_CMDC_STATUS_OK;
    }
    else
    {
        /*MISRA*/
    }
    return status;
}



SYSTEM_STATUS test_cmdc_xml_GetBool(TEST_CMDC_OBJECT_HANDLE        xml_object_bool,
                          uint32_t object_type,
                          uint32_t                     prop_id_bool,
                          CMDC_API_Boolean_Type_t      *property)
{

    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    DOMString prop_bool = NULL;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_xml_GetBool"));
    
    do
    {
        status = test_cmdc_Get_property_propID((TEST_CMDC_OBJECT_HANDLE)xml_object_bool, object_type, prop_id_bool, &prop_bool);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : test_cmdc_Get_property_propID Failed"));
            break;
        }
        status = test_cmdc_xml_toBool(prop_bool,property);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
        if(TEST_CMDC_STATUS_OK != status)
        {
            CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : test_cmdc_xml_toBool Failed"));
            break;
        }
        SYSTEMUTIL_XML_FreeDOMString(prop_bool,cmdc_test_ctx);
    }while(0);
    
    CMDC_TEST_FUNC_EXIT(0);
    return status;
}

SYSTEM_STATUS test_cmdc_xml_GetSysLoc(TEST_CMDC_OBJECT_HANDLE    xml_object_sysloc,
                             uint32_t                 object_type,
                             uint32_t                 prop_id_sysloc,
                             uint8_t                **property)
{

    SYSTEM_STATUS status = TEST_CMDC_STATUS_FAILED;
    DOMString prop_sysloc = NULL;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_xml_GetInteger"));

    status = test_cmdc_Get_property_propID(xml_object_sysloc, object_type,prop_id_sysloc, &prop_sysloc);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
    if(TEST_CMDC_STATUS_OK != status)
    {
        CMDC_TEST_ERROR(("TEST_CMDC_BB_XML : test_cmdc_Get_property_propID Failed"));
    }        
    else
    { 
        *property = (uint8_t *)malloc((strlen((char *)prop_sysloc) + 1)*sizeof(uint8_t));
        if(*property == NULL)
        {
           CMDC_TEST_ERROR(("Property is NULL\n"));
        }
        strcpy((char *)*property,(char *)prop_sysloc);
    } 
    if(NULL != prop_sysloc)
    {
        SYSTEMUTIL_XML_FreeDOMString(prop_sysloc,cmdc_test_ctx);
    }
    CMDC_TEST_FUNC_EXIT(0);
    return status;
}

void test_cmdc_xml_CloseXML(TEST_CMDC_XML_HANDLE    xml_handle)
{
    SYSTEMUTIL_XML_NodeList_free(xml_handle->obj_list);

    SYSTEMUTIL_XML_Document_free(xml_handle->doc);
    
    free(xml_handle);

    SYSTEMUTIL_CTX_ContextDestroy(cmdc_test_ctx);
}





