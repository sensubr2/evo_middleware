/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MH CORE
*  Task/Module Name    : Navigator
*  File Name           : navigator_utils.c
*  Author              : Chandrashekar D kadlajji/T.Keerthi Kumar
*  Originated          :
*  Description         : This contains the Navigator utility functions implementations.
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760*/
/* ANSI includes */
#include <stdio.h>
#include <malloc.h>

/*API Include*/
#include "parambagtypes.h"
#include "parambagapi.h"

/*Intermodule Include*/
#include "systemutil_xml.h"
#include "navitypes.h"
#include "naviapi.h"

/*Intramodule Include*/
#include "navigator_utils.h"
#include "navigator_internal.h"
#include "navigator_port.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760*/

extern char *strdup(const char *s);

typedef void (*ServiceInfoParseHdlr)(NAV_DEV_SUBSCRIBE_PARAM_HDLR * p_hdlr, SYSTEMUTIL_XML_Element_t p_service);

static void NAV_DLNAUTIL_FetchServiceID(NAV_DEV_SUBSCRIBE_PARAM_HDLR * p_hdlr, SYSTEMUTIL_XML_Element_t p_service);

static void NAV_DLNAUTIL_FetchControlURL(NAV_DEV_SUBSCRIBE_PARAM_HDLR * p_hdlr, SYSTEMUTIL_XML_Element_t p_service);

static void NAV_DLNAUTIL_FetchEventSubURL(NAV_DEV_SUBSCRIBE_PARAM_HDLR * p_hdlr, SYSTEMUTIL_XML_Element_t p_service);

static ServiceInfoParseHdlr NAV_FP_DLNAUTIL_ServiceInfoParseHdlr[] =
                                                    {
                                                        NAV_DLNAUTIL_FetchServiceID,
                                                        NAV_DLNAUTIL_FetchControlURL,
                                                        NAV_DLNAUTIL_FetchEventSubURL,
                                                        NULL
                                                    };


 /******************************************************************************
 *
 *  Function Name : NAV_DlnaUtil_GetElementValue
 *
 ******************************************************************************/
 /*!
 *     \brief -
 *
 *
 *      \return  -
 *
 ******************************************************************************/
char *NAV_DlnaUtil_GetElementValue(SYSTEMUTIL_XML_Element_t element )
{
    char *temp = NULL;
    SYSTEMUTIL_XML_Node_t child = SYSTEMUTIL_XML_Node_getFirstChild( ( SYSTEMUTIL_XML_Node_t  ) element );

    if((child != 0) && (SYSTEMUTIL_XML_Node_getNodeType( child ) == eTEXT_NODE))
    {
        temp = NAV_STRDUP( (SYSTEMUTIL_XML_Node_getNodeValue(child)) );
    }

    return temp;
}

 /******************************************************************************
 *
 *  Function Name : NAV_DlnaUtil_GetFirstServiceList
 *
 ******************************************************************************/
 /*!
 *     \brief -
 *
 *
 *      \return  -
 *
 ******************************************************************************/
SYSTEMUTIL_XML_NodeList_t NAV_DlnaUtil_GetFirstServiceList(SYSTEMUTIL_XML_Document_t doc)
{
    SYSTEMUTIL_XML_NodeList_t ServiceList = NULL;
    SYSTEMUTIL_XML_NodeList_t servlistnodelist = NULL;
    SYSTEMUTIL_XML_Node_t servlistnode = NULL;

    servlistnodelist = SYSTEMUTIL_XML_Document_getElementsByTagName(doc, (const NAV_UBYTE *)NAV_SERVICE_LIST_STR);
    if(servlistnodelist && SYSTEMUTIL_XML_NodeList_length(servlistnodelist))
    {
        /*we only care about the first service list, from the root device*/
        servlistnode = SYSTEMUTIL_XML_NodeList_item( servlistnodelist, 0 );

        /*create as list of DOM nodes*/
        ServiceList = SYSTEMUTIL_XML_Element_getElementsByTagName((SYSTEMUTIL_XML_Element_t )servlistnode, (const NAV_UBYTE *)NAV_SERVICE_STR);
    }

    if(servlistnodelist)
        SYSTEMUTIL_XML_NodeList_free( servlistnodelist );

    return ServiceList;
}

 /******************************************************************************
 *
 *  Function Name : NAV_DlnaUtil_GetFirstDocumentItem
 *
 ******************************************************************************/
 /*!
 *     \brief This function parses the XML document and searches for intended string.
 *
 *
 *      \return  Returns the pointer of the string found in the XML document.
 *
 ******************************************************************************/
NAV_UBYTE* NAV_DlnaUtil_GetFirstDocumentItem(SYSTEMUTIL_XML_Document_t doc, const NAV_UBYTE *item)
{
    SYSTEMUTIL_XML_NodeList_t nodeList = NULL;
    SYSTEMUTIL_XML_Node_t textNode = NULL;
    SYSTEMUTIL_XML_Node_t tmpNode = NULL;
    NAV_UBYTE *ret = NULL;
    NAV_ULONG list_index = 0;

    nodeList = SYSTEMUTIL_XML_Document_getElementsByTagName( doc, (const NAV_UBYTE *)item);

    if( nodeList )
    {
        if(NULL != ( tmpNode = SYSTEMUTIL_XML_NodeList_item(nodeList, list_index)))
        {
            textNode = SYSTEMUTIL_XML_Node_getFirstChild(tmpNode);

            if( SYSTEMUTIL_XML_Node_getNodeValue(textNode))
            {
                ret = (NAV_UBYTE *)NAV_STRDUP(SYSTEMUTIL_XML_Node_getNodeValue(textNode));
            }
        }
    }

    if( nodeList )
    {
        SYSTEMUTIL_XML_NodeList_free( nodeList );
    }

    return ret;
}

 /******************************************************************************
 *
 *  Function Name : NAV_DlnaUtil_GetFirstElementItem
 *
 ******************************************************************************/
 /*!
 *     \brief -
 *
 *
 *      \return  -
 *
 ******************************************************************************/
NAV_UBYTE *NAV_DlnaUtil_GetFirstElementItem(SYSTEMUTIL_XML_Element_t element,const NAV_UBYTE *item )
{
    SYSTEMUTIL_XML_NodeList_t nodeList = NULL;
    SYSTEMUTIL_XML_Node_t textNode = NULL;
    SYSTEMUTIL_XML_Node_t tmpNode = NULL;
    NAV_UBYTE * ret = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DlnaUtil_GetFirstElementItem");

    nodeList = SYSTEMUTIL_XML_Element_getElementsByTagName( element, item );
    if( nodeList == NULL )
    {
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"Element %s not found in XML Node",item));
        return NULL;
    }

    if( ( tmpNode = SYSTEMUTIL_XML_NodeList_item( nodeList, 0 ) ) == NULL )
    {
         NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Error finding the XML Node"));
        SYSTEMUTIL_XML_NodeList_free( nodeList );
        return NULL;
    }

    textNode = SYSTEMUTIL_XML_Node_getFirstChild( tmpNode );

    ret = (NAV_UBYTE *)NAV_STRDUP(SYSTEMUTIL_XML_Node_getNodeValue(textNode));
    if( !ret )
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Error allocating memory for %s in XML Node",item));
        SYSTEMUTIL_XML_NodeList_free( nodeList );
        return NULL;
    }

    SYSTEMUTIL_XML_NodeList_free( nodeList );

    return ret;
}

 /******************************************************************************
 *
 *  Function Name : NAV_DlnaUtil_FindAndParseService
 *
 ******************************************************************************/
 /*!
 *     \brief -
 *
 *
 *      \return  -
 *
 ******************************************************************************/
static NAV_BOOL NAV_DLNAUTIL_IsServiceSupported(NAV_UBYTE * p_str1, NAV_UBYTE * p_str2)
{
    NAV_BOOL ret_flag = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_DLNAUTIL_IsServiceSupported");

    if(NAV_STRCMP(p_str1, p_str2) == 0)
        ret_flag = NAV_TRUE;
    else
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Service Type is not Supported [%s][%s]", p_str1, p_str2));

    return ret_flag;
}

static void NAV_DLNAUTIL_FetchServiceID(NAV_DEV_SUBSCRIBE_PARAM_HDLR * p_hdlr, SYSTEMUTIL_XML_Element_t p_service)
{
    p_hdlr->p_service_id = NAV_DlnaUtil_GetFirstElementItem(p_service, (const NAV_UBYTE *)NAV_SERVICE_ID_STR);
}

static NAV_UBYTE * NAV_DLNAUTIL_FrameServiceURL(NAV_UBYTE *p_base_url, NAV_UBYTE *p_sub_url)
{
    NAV_UBYTE *p_dst = NULL;
    NAV_LOG_DECLARE_FUNCTION("NAV_DLNAUTIL_FrameServiceURL");

    if((NULL != p_base_url) && (NULL != p_sub_url))
    {
        p_dst = NAV_PORT_malloc(NAV_STRLEN(p_base_url) + NAV_STRLEN(p_sub_url) + 1);
        if(NULL != p_dst)
        {
            sprintf((char *)p_dst, "%s:%s", p_base_url, p_sub_url);
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Service URL String: [%s]", p_dst));
        }
    }

    return p_dst;/*NOTE: Caller of this function has to free the memory*/
}

static void NAV_DLNAUTIL_DestroyServiceURL(NAV_UBYTE * p_service_url)
{
    if(NULL != p_service_url)
    {
        free(p_service_url);
        p_service_url = NULL;
    }
}

static void NAV_DLNAUTIL_FetchControlURL(NAV_DEV_SUBSCRIBE_PARAM_HDLR * p_hdlr, SYSTEMUTIL_XML_Element_t p_service)
{
    NAV_UBYTE * p_ret_url = NULL;
    NAV_UBYTE * p_base_url = NULL;
    NAV_UBYTE * p_control_url = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DLNAUTIL_FetchControlURL");

    p_ret_url = NAV_DlnaUtil_GetFirstDocumentItem(p_hdlr->xml_doc, (const NAV_UBYTE *)NAV_URL_BASE_STR);
    if(NULL == p_ret_url)
    {
        p_base_url = p_hdlr->p_location;
    }
    else
    {
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"Location URL is NULL"));
    }

    p_control_url = NAV_DlnaUtil_GetFirstElementItem(p_service, (const NAV_UBYTE *)NAV_CONTROL_URL_STR);
    if(NULL != p_control_url)
    {
        p_hdlr->p_control_url = NAV_DLNAUTIL_FrameServiceURL(p_base_url, p_control_url);
    }
    else
    {
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"Control URL is NULL"));
    }

    NAV_DLNAUTIL_DestroyServiceURL(p_control_url);
    NAV_DLNAUTIL_DestroyServiceURL(p_ret_url);

}

static void NAV_DLNAUTIL_FetchEventSubURL(NAV_DEV_SUBSCRIBE_PARAM_HDLR * p_hdlr, SYSTEMUTIL_XML_Element_t p_service)
{
    NAV_UBYTE * p_ret_url = NULL;
    NAV_UBYTE * p_base_url = NULL;
    NAV_UBYTE * p_event_sub_url = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DLNAUTIL_FetchEventSubURL");

    p_ret_url = NAV_DlnaUtil_GetFirstDocumentItem(p_hdlr->xml_doc, (const NAV_UBYTE *)NAV_URL_BASE_STR);
    if(NULL == p_ret_url)
    {
        p_base_url = p_hdlr->p_location;
    }
    else
    {
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"Location URL is NULL"));
    }

    p_event_sub_url = NAV_DlnaUtil_GetFirstElementItem(p_service, (const NAV_UBYTE *)NAV_EVENT_SUB_URL_STR);
    if(NULL != p_event_sub_url)
    {
        p_hdlr->p_event_sub_url = NAV_DLNAUTIL_FrameServiceURL(p_base_url, p_event_sub_url);
    }
    else
    {
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,"Event Sub URL is NULL"));
    }

    NAV_DLNAUTIL_DestroyServiceURL(p_event_sub_url);
    NAV_DLNAUTIL_DestroyServiceURL(p_ret_url);
}

static NAV_BOOL NAV_DLNAUTIL_ParseServiceInfo(NAV_DEV_SUBSCRIBE_PARAM_HDLR * p_hdlr,
                                              SYSTEMUTIL_XML_Element_t p_service)
{
    NAV_UBYTE count = 0;
    NAV_LOG_DECLARE_FUNCTION("NAV_DLNAUTIL_ParseServiceInfo");
    NAV_LOG_ENTRY();
    while(NAV_FP_DLNAUTIL_ServiceInfoParseHdlr[count] != NULL)
    {
        NAV_FP_DLNAUTIL_ServiceInfoParseHdlr[count](p_hdlr, p_service);
        count++;
    }
    NAV_LOG_EXIT();
    return NAV_TRUE;
}

static NAV_BOOL NAV_DLNAUTIL_ParseServiceList(NAV_DEV_SUBSCRIBE_PARAM_HDLR * p_hdlr,
                                              SYSTEMUTIL_XML_NodeList_t p_service_list)
{
    NAV_BOOL ret_flag = NAV_FALSE;
    NAV_ULONG count = 0;
    NAV_ULONG list_len = 0;
    NAV_UBYTE * p_service_type = NULL;
    SYSTEMUTIL_XML_Element_t p_service = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DLNAUTIL_ParseServiceList");

    list_len = SYSTEMUTIL_XML_NodeList_length(p_service_list);

    for(count = 0; ((count < list_len) && (NAV_FALSE == ret_flag)); count++)
    {
        p_service = (SYSTEMUTIL_XML_Element_t)SYSTEMUTIL_XML_NodeList_item(p_service_list, count);
        p_service_type = NAV_DlnaUtil_GetFirstElementItem(p_service, (const NAV_UBYTE *)NAV_SERVICE_TYPE_STR);
        if(NULL != p_service_type)
        {
            NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT, "Parsing for Service[%d:%s]", count, p_service_type));

            if(NAV_TRUE == NAV_DLNAUTIL_IsServiceSupported(p_service_type, p_hdlr->p_service_name))
                    ret_flag = NAV_DLNAUTIL_ParseServiceInfo(p_hdlr, p_service);

            free(p_service_type);
        }
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Flag: %d", ret_flag));

    return ret_flag;
}

static void NAV_DLNAUTIL_DestroyServiceMemory(NAV_DEV_SUBSCRIBE_PARAM_HDLR * p_hdlr)
{
    if(NULL != p_hdlr)
    {/*Free memory alloced during Parsing, only*/
        if(NULL != p_hdlr->p_service_id)
        {
            free(p_hdlr->p_service_id); /*strdup memory*/
            p_hdlr->p_service_id = NULL;
        }

        if(NULL != p_hdlr->p_control_url)
        {
            NAV_PORT_free(p_hdlr->p_control_url);
            p_hdlr->p_control_url = NULL;
        }

        if(NULL != p_hdlr->p_event_sub_url)
        {
            NAV_PORT_free(p_hdlr->p_event_sub_url);
            p_hdlr->p_event_sub_url = NULL;
        }
    }
}

NAV_BOOL NAV_DlnaUtil_FindAndParseService(NAV_DEV_SUBSCRIBE_PARAM_HDLR * p_hdlr)
{
    NAV_BOOL ret_flag = NAV_FALSE;
    SYSTEMUTIL_XML_NodeList_t p_service_list = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DlnaUtil_FindAndParseService");

    p_service_list = NAV_DlnaUtil_GetFirstServiceList(p_hdlr->xml_doc);
    if(NULL != p_service_list)
    {
        ret_flag = NAV_DLNAUTIL_ParseServiceList(p_hdlr, p_service_list);
        SYSTEMUTIL_XML_NodeList_free(p_service_list);
    }

    if(NAV_TRUE != ret_flag)
        NAV_DLNAUTIL_DestroyServiceMemory(p_hdlr);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Flag: %d", ret_flag));

    return ret_flag;
}



