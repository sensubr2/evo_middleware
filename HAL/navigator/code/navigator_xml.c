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
 *  File Name           : navigator_xml.c
 *  Author              : T.Keerthi Kumar
 *  Originated          :
 *
 *  Description         : This file contains that process and handles XML Processing
 *                        functions.
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/
#include <stdio.h>
#include <string.h>

/* Intra module header files */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "systemutil_xml.h"
#include "memman_api.h"
#include "memman.h"
#include "navigator_internal.h"
#include "navigator_xml.h"
#include "navigator_port.h"

/* Inter module header files */
#include "ssm_upnp.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

/********************************** MACROS ************************************/
/* Navigator Memory pool name */
#define NAV_XML_MEMORY_POOL_NAME    "NAVIGATOR_XML_MEMORY_POOL"

/* Navigator Memory pool size */
#define NAV_XML_MEMORY_POOL_SIZE    (258048)

/*************************** GLOBAL Parameters ********************************/
MEMMAN_API_MemoryPoolHandle * f_nav_xml_mempool_handle = NULL;

SYSTEMUTIL_CTX_Context f_nav_xml_context = NULL;

typedef struct _element_ns_hdlr
{
    SYSTEMUTIL_XML_Node_t parent_node;
    DOMString element_name;
    DOMString attr_ns_node_name;
    DOMString attr_ns_value;
    SYSTEMUTIL_XML_Element_t *new_element;
}NAV_XML_ELEMENT_NS_HDLR ;


typedef struct _element_attr_hdlr
{
    SYSTEMUTIL_XML_Node_t element_node;
    DOMString attr_name;
    DOMString attr_value;
}NAV_XML_ELEMENT_ATTR_HDLR ;


/************************ Internal Function Prototypes ************************/
static SYSTEM_STATUS NAV_XML_MemoryFree(void *ptr);
static void* NAV_XML_AllocMemory(NAV_UINT32 size);
static int NAV_XML_PrintMsg(char *msg);
static int NAV_XML_PrintError(char *msg);
static NAV_API_STATUS NAV_XML_MemManInit(void);
static NAV_API_STATUS NAV_XML_SysXMLInit(void);
static NAV_API_STATUS NAV_XML_MemPoolCreate(void);
static NAV_API_STATUS NAV_XML_SysContextCreate(void);
static NAV_BOOL NAV_XML_ValidateParentParam(NAV_XML_ELEMENT_NS_HDLR *p_hdlr);
static NAV_BOOL NAV_XML_ValidateElementParam(NAV_XML_ELEMENT_NS_HDLR *p_hdlr);
static NAV_BOOL NAV_XML_AttributeNodeParam(NAV_XML_ELEMENT_NS_HDLR *p_hdlr);
static NAV_BOOL NAV_XML_ValidateElementNodeParam(NAV_XML_ELEMENT_ATTR_HDLR *p_hdlr);
static NAV_BOOL NAV_XML_AttributeParam(NAV_XML_ELEMENT_ATTR_HDLR *p_hdlr);
static void NAV_XML_FreeNodeList(SYSTEMUTIL_XML_NodeList_t node_list);

typedef NAV_API_STATUS (* CreateContextHdlrs)(void);

typedef NAV_BOOL (*ValidateChildElementHdlrs)(NAV_XML_ELEMENT_NS_HDLR *p_hdlr);

typedef NAV_BOOL (*ValidateSetAttributeHdlrs)(NAV_XML_ELEMENT_ATTR_HDLR *p_hdlr);


static ValidateSetAttributeHdlrs NAV_FP_ValidateSetAttributeHdlrs[] =
                                                    {
                                                        NAV_XML_ValidateElementNodeParam,
                                                        NAV_XML_AttributeParam,
                                                        NULL
                                                    };

static ValidateChildElementHdlrs NAV_FP_ValidateChildElementHdlrs[] =
                                                    {
                                                        NAV_XML_ValidateParentParam,
                                                        NAV_XML_ValidateElementParam,
                                                        NAV_XML_AttributeNodeParam,
                                                        NULL
                                                    };

static CreateContextHdlrs NAV_FP_CreateContextHdlrs[] =
                                                    {
                                                        NAV_XML_MemManInit,
                                                        NAV_XML_SysXMLInit,
                                                        NAV_XML_MemPoolCreate,
                                                        NAV_XML_SysContextCreate,
                                                        NULL
                                                    };
/************************ Browse Function Definitions ************************/

/*******************************************************************************
 *
 *  Function Name : NAV_XML_MemoryFree
 *
 *******************************************************************************/
/*!
 *  \brief    : This function frees the memory allocated for Systemutil_xml.
 *
 *  \param[in]: void *: Memory pointer whose pointing memory to be freed.
 *
 *  \return   :
 *              #MEMMAN_API_STATUS_OK :If memory block was successfully freed.
 *              #MEMMAN_API_STATUS_NULL_POINTER : If pool or handle is null
 *******************************************************************************/
static SYSTEM_STATUS NAV_XML_MemoryFree(void *ptr)
{
    return MEMMAN_API_FreeStaticP(f_nav_xml_mempool_handle, ptr);
}


/*******************************************************************************
 *
 *  Function Name : NAV_XML_AllocMemory
 *
 *******************************************************************************/
/*!
 *  \brief    : This function allocate the memory for Systemutil_xml.
 *
 *  \param[in]: NAV_UINT32 size: Number of memory bytes to be allocated.
 *
 *  \return   :
 *              void* : start address for newly allocated block.
 *              NULL  : if the block could not be allocated.
 *******************************************************************************/
static void* NAV_XML_AllocMemory(NAV_UINT32 size)
{
    return MEMMAN_API_AllocStaticP(f_nav_xml_mempool_handle, size);
}

/*******************************************************************************
 *
 *  Function Name : NAV_XML_PrintMsg
 *
 *******************************************************************************/
/*!
 *  \brief    : This function prints the message from Systemutil_xml.
 *
 *  \param[in]: const char*: Pointer to the message to be printed
 *
 *  \return   : int : Number bytes printed
 *              [Note: Currently this return is not supported. Always returns zero]
 *******************************************************************************/
static int NAV_XML_PrintMsg(char *msg)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_XML_PrintMsg");

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"%s",msg));
    msg = msg; /*To avoid PC Lint warnings*/
    return 0;
}


/*******************************************************************************
 *
 *  Function Name : NAV_XML_PrintError
 *
 *******************************************************************************/
/*!
 *  \brief    : This function prints the error message from Systemutil_xml.
 *
 *  \param[in]: const char*: Pointer to the message to be printed
 *
 *  \return   : int : Number bytes printed
 *              [Note: Currently this return is not supported. Always returns zero]
 *******************************************************************************/
static int NAV_XML_PrintError(char *msg)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_XML_PrintError");

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"%s",msg));
    msg = msg; /*To avoid PC Lint warnings*/
    return 0;
}

/******************************************************************************
*
*  Function Name : NAV_XML_CreateContext
*
******************************************************************************/
/*!
*  \brief     This function is used to allocate memory pool for system util and
*             for creating context for systemutil_xml .
*
*  \param[in]: None
*
*  \return    NAV_API_STATUS:
*                  - NAV_STATUS_OK - If succesful with the creation of context.
*                  - NAV_STATUS_NOT_OK - If context creation failed.
*
******************************************************************************/
static NAV_API_STATUS NAV_XML_MemManInit(void)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_XML_MemManInit");

    if (MEMMAN_API_STATUS_OK != MEMMAN_API_Init())
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"MEMMAN_API_Init failed in Navigator"));
        nav_status = NAV_STATUS_NOT_OK;
    }
    return nav_status;
}

static NAV_API_STATUS NAV_XML_SysXMLInit(void)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_XML_SysXMLInit");
    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Init())
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"SYSTEMUTIL XML init failure"));
        (void)MEMMAN_API_Term();
        nav_status = NAV_STATUS_NOT_OK;
    }
    return nav_status;
}

static NAV_API_STATUS NAV_XML_MemPoolCreate(void)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_XML_MemPoolCreate");
    if(MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolCreateP(&f_nav_xml_mempool_handle,
                                                               NAV_XML_MEMORY_POOL_NAME,
                                                               0,NULL,NAV_XML_MEMORY_POOL_SIZE,
                                                               MEMMAN_API_MEMORY_POOL_NO_CHUNK,0U))
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Navigator XML Memory pool creation failed"));
        (void)SYSTEMUTIL_XML_Term();
        (void)MEMMAN_API_Term();
        nav_status = NAV_STATUS_NOT_OK;
    }
    return nav_status;
}

static NAV_API_STATUS NAV_XML_SysContextCreate(void)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_XML_SysContextCreate");

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(&f_nav_xml_context, NAV_XML_AllocMemory,
                                                             NAV_XML_MemoryFree, NAV_XML_PrintMsg,
                                                             NAV_XML_PrintError))
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Failed to create SYSTEMUTIL XML context"));
        (void)MEMMAN_API_MemoryPoolDestroyP(f_nav_xml_mempool_handle);
        f_nav_xml_mempool_handle = NULL;
        (void)SYSTEMUTIL_XML_Term();
        (void)MEMMAN_API_Term();
        nav_status = NAV_STATUS_NOT_OK;
    }
    return nav_status;
}

NAV_API_STATUS NAV_XML_CreateContext(void)
{
    NAV_API_STATUS status = NAV_STATUS_OK;
    NAV_UBYTE l_index = 0;
    /*TODO: Uninit also need to follow FP handlers procedure*/
    while((NAV_FP_CreateContextHdlrs[l_index] != NULL) && (NAV_STATUS_OK == status))
    {
        status = NAV_FP_CreateContextHdlrs[l_index]();
        l_index++;
    }

    return status;
}

/******************************************************************************
*
*  Function Name : NAV_XML_ContextDestroy
*
******************************************************************************/
/*!
*  \brief   This function is used to Destroy the Navigator Context and related
*           settings.
*
*  \param[in]: None
*
*  \return    NAV_API_STATUS:
*                  - NAV_STATUS_OK - If succesful with the creation of context.
*                  - NAV_STATUS_NOT_OK - If context creation failed.
*
******************************************************************************/
NAV_API_STATUS NAV_XML_ContextDestroy(void)
{
    (void)SYSTEMUTIL_XML_Term();

    (void)SYSTEMUTIL_CTX_ContextDestroy(f_nav_xml_context);
    f_nav_xml_context = NULL;

    if (f_nav_xml_mempool_handle != NULL)
    {
       (void)MEMMAN_API_MemoryPoolDestroyP(f_nav_xml_mempool_handle);
       f_nav_xml_mempool_handle = NULL;
    }
    (void)MEMMAN_API_Term();

    return NAV_STATUS_OK;
}

/******************************************************************************
*
*  Function Name : NAV_XML_GetContextHandle
*
******************************************************************************/
/*!
*  \brief   This function returns the Navigator's XML Context handle
*
*  \param[in]: None
*
*  \return    SYSTEMUTIL_CTX_Context: Navigator XML Context Handle
*             Valid Context handle: If XML Context is created
*             NULL : If XML Context is not created
*
******************************************************************************/
SYSTEMUTIL_CTX_Context NAV_XML_GetContextHandle(void)
{
    return f_nav_xml_context;
}



SYSTEMUTIL_XML_Document_t NAV_XML_CloneDocument(SYSTEMUTIL_XML_Document_t xml_doc)
{/*CQ1477913 : RootContainerBrowse*/
    SYSTEMUTIL_XML_Document_t cloned_xml;
    SYSTEMUTIL_XML_Node_t imported_node;
    SYSTEMUTIL_XML_Node_t node_to_be_ported;
    SYSTEMUTIL_XML_Node_t attr_node = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_XML_CloneDocument");
    NAV_LOG_ENTRY();

    if(NAV_STATUS_OK != NAV_XML_CreateDocument(&cloned_xml))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to create XML Action Request"));
    }
    else
    {
        node_to_be_ported = xml_doc->n.firstChild;

        while(node_to_be_ported != NULL)
        {

            imported_node = SYSTEMUTIL_XML_Node_cloneNode(node_to_be_ported, (bool)NAV_TRUE, f_nav_xml_context);

            if(imported_node)
            {
                attr_node = imported_node->firstAttr;
                /*set the owner doc for all attributes of the node*/
                while(attr_node)
                {
                    attr_node->ownerDocument = cloned_xml;
                    attr_node = attr_node->nextSibling;
                }

                SYSTEMUTIL_XML_Node_appendChild(&cloned_xml->n, imported_node);

            }

            node_to_be_ported = node_to_be_ported->nextSibling;
        }
    }
    NAV_LOG_EXIT();

    return cloned_xml;

}
/******************************************************************************
*
*  Function Name : NAV_XML_CreateDocument
*
******************************************************************************/
/*!
*  \brief   This function creates an XML Document using Systemutil interfaces
*
*  \param[in]: SYSTEMUTIL_XML_Document_t *: Pointer to hold XML Document reference
*
*  \return    NAV_API_STATUS:
*                  - NAV_STATUS_OK - If XML Document creation is successful
*                  - NAV_STATUS_NOT_OK - If Document creation is failed
*
******************************************************************************/
NAV_API_STATUS NAV_XML_CreateDocument(SYSTEMUTIL_XML_Document_t * xml_doc)
{
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;
    NAV_API_STATUS nav_status = NAV_STATUS_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_XML_CreateDocument");

    sys_status = SYSTEMUTIL_XML_Document_createDocument(xml_doc, f_nav_xml_context);

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
       NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                       "XML Document creation failed in Navigator [error: 0x%x]",sys_status));
       nav_status = NAV_STATUS_NOT_OK;
    }
    return nav_status;
}

/******************************************************************************
*
*  Function Name : NAV_XML_DestroyDocument
*
******************************************************************************/
/*!
*  \brief   This function destroys an XML Document using Systemutil interfaces
*
*  \param[in]: SYSTEMUTIL_XML_Document_t : Pointer to hold XML Document reference
*
*  \return    NAV_API_STATUS:
*                  - NAV_STATUS_OK - If XML Document destruction is successful
*                  - NAV_STATUS_NOT_OK - If Document destruction failed
*
******************************************************************************/
void NAV_XML_DestroyDocument(SYSTEMUTIL_XML_Document_t xml_doc)
{
    SYSTEMUTIL_XML_Document_free(xml_doc);
}

static NAV_BOOL NAV_XML_ValidateParentParam(NAV_XML_ELEMENT_NS_HDLR *p_hdlr)
{
    NAV_BOOL ret_status = NAV_TRUE;

    if(NULL == p_hdlr->parent_node)
        ret_status = NAV_FALSE;

    return ret_status;
}

static NAV_BOOL NAV_XML_ValidateElementNodeParam(NAV_XML_ELEMENT_ATTR_HDLR *p_hdlr)
{
    NAV_BOOL ret_status = NAV_TRUE;

    if(NULL == p_hdlr->element_node)
        ret_status = NAV_FALSE;

    return ret_status;
}

static NAV_BOOL NAV_XML_ValidateElementParam(NAV_XML_ELEMENT_NS_HDLR *p_hdlr)
{
    NAV_BOOL ret_status = NAV_TRUE;

    if((NULL == p_hdlr->element_name) || (NULL == p_hdlr->new_element))
        ret_status = NAV_FALSE;

    return ret_status;
}


static NAV_BOOL NAV_XML_AttributeParam(NAV_XML_ELEMENT_ATTR_HDLR *p_hdlr)
{
    NAV_BOOL ret_status = NAV_TRUE;

    if((NULL == p_hdlr->attr_name) || (NULL == p_hdlr->attr_value))
        ret_status = NAV_FALSE;

    return ret_status;
}

static NAV_BOOL NAV_XML_AttributeNodeParam(NAV_XML_ELEMENT_NS_HDLR *p_hdlr)
{
    NAV_BOOL ret_status = NAV_TRUE;

    if((NULL == p_hdlr->attr_ns_node_name) || (NULL == p_hdlr->attr_ns_value))
        ret_status = NAV_FALSE;

    return ret_status;
}

static NAV_BOOL NAV_XML_AppendChildElementNSSanity(NAV_XML_ELEMENT_NS_HDLR *p_hdlr)
{
    NAV_BOOL ret_status = NAV_TRUE;
    NAV_UBYTE l_index = 0;

    while((NAV_FP_ValidateChildElementHdlrs[l_index]!= NULL) && (ret_status == NAV_TRUE))
    {
        ret_status = NAV_FP_ValidateChildElementHdlrs[l_index](p_hdlr);
        l_index++;
    }

    return ret_status ;
}

static NAV_BOOL NAV_XML_SetAttributeSanity(NAV_XML_ELEMENT_ATTR_HDLR *p_hdlr)
{
    NAV_BOOL ret_status = NAV_TRUE;
    NAV_UBYTE l_index = 0;

    while((NAV_FP_ValidateSetAttributeHdlrs[l_index]!= NULL) && (ret_status == NAV_TRUE))
    {
        ret_status = NAV_FP_ValidateSetAttributeHdlrs[l_index](p_hdlr);
        l_index++;
    }

    return ret_status ;
}

static SYSTEMUTIL_XML_Element_t NAV_XML_GetElementWithNS(SYSTEMUTIL_XML_Node_t parent_node,
                                                    const DOMString attr_ns_value, const DOMString element_name)
{
    SYSTEMUTIL_XML_Element_t new_element_node = NULL;
    SYSTEMUTIL_XML_Document_t parent_doc = NULL;
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;

    NAV_LOG_DECLARE_FUNCTION("NAV_XML_GetElementWithNS");

    parent_doc = SYSTEMUTIL_XML_Node_getOwnerDocument(parent_node);
    sys_status = SYSTEMUTIL_XML_Document_createElementNS(parent_doc, attr_ns_value,
                                                         element_name, &new_element_node);
    if(!SYSTEM_STATUS_IS_OK(sys_status))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to create Element Node for Doc[error:0x%x]",sys_status));
        new_element_node = NULL;
    }
    return new_element_node;
}

/******************************************************************************
*
*  Function Name : NAV_XML_SetAttribute
*
******************************************************************************/
/*!
*  \brief   This function appends a new child element to given parent node
*
*
*  \param[in]:
*
*  \return    NAV_API_STATUS:
*                  - NAV_STATUS_OK - If appending child element is success
*                  - NAV_STATUS_NOT_OK - If appending child element fails
*
******************************************************************************/
NAV_API_STATUS NAV_XML_SetAttribute(SYSTEMUTIL_XML_Node_t element_node,
                                    const DOMString attr_name,
                                    const DOMString attr_value)
{
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_XML_ELEMENT_ATTR_HDLR element_attr_hdlr = {0};

    element_attr_hdlr.element_node = element_node;
    element_attr_hdlr.attr_name = (DOMString)attr_name;
    element_attr_hdlr.attr_value = (DOMString)attr_value;

    if(NAV_TRUE == NAV_XML_SetAttributeSanity(&element_attr_hdlr))
    {
        sys_status = SYSTEMUTIL_XML_Element_setAttribute((SYSTEMUTIL_XML_Element_t)element_node, attr_name, attr_value);
        if(SYSTEM_STATUS_IS_OK(sys_status))
        {
            nav_status = NAV_STATUS_OK;
        }
    }
    return nav_status ;
}

/******************************************************************************
*
*  Function Name : NAV_XML_AppendNewChildElementNS
*
******************************************************************************/
/*!
*  \brief   This function appends a new child element to given parent node
*
*
*  \param[in]:
*
*  \return    NAV_API_STATUS:
*                  - NAV_STATUS_OK - If appending child element is success
*                  - NAV_STATUS_NOT_OK - If appending child element fails
*
******************************************************************************/
NAV_API_STATUS NAV_XML_AppendNewChildElementNS(SYSTEMUTIL_XML_Node_t parent_node,
                                               const DOMString element_name,
                                               const DOMString attr_ns_node_name,
                                               const DOMString attr_ns_value,
                                               SYSTEMUTIL_XML_Element_t *new_element)
{
    SYSTEMUTIL_XML_Element_t new_element_node = NULL;
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_XML_ELEMENT_NS_HDLR element_ns_hdlr = {0};

    element_ns_hdlr.attr_ns_node_name = (DOMString)attr_ns_node_name;
    element_ns_hdlr.attr_ns_value = (DOMString)attr_ns_value;
    element_ns_hdlr.element_name = (DOMString)element_name;
    element_ns_hdlr.new_element = new_element;
    element_ns_hdlr.parent_node = parent_node;

    if(NAV_TRUE == NAV_XML_AppendChildElementNSSanity(&element_ns_hdlr))
    {
        new_element_node = NAV_XML_GetElementWithNS(parent_node, attr_ns_value, element_name);
        sys_status = SYSTEMUTIL_XML_Element_setAttribute(new_element_node, attr_ns_node_name, attr_ns_value);
        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            sys_status = SYSTEMUTIL_XML_Node_appendChild(parent_node,(SYSTEMUTIL_XML_Node_t)new_element_node);
            if(SYSTEM_STATUS_IS_OK(sys_status))
            {
                *new_element = new_element_node;
                nav_status = NAV_STATUS_OK;
            }
            else
            {
                SYSTEMUTIL_XML_Element_free(new_element_node);
            }
        }
    }

    return nav_status ;
}

/******************************************************************************
*
*  Function Name : NAV_XML_AppendNewChildElement
*
******************************************************************************/
/*!
*  \brief   This function appends a new child element to an existing parent node
*
*  \param[in]:
*
*  \return    NAV_API_STATUS:
*                  - NAV_STATUS_OK - If appending child element is success
*                  - NAV_STATUS_NOT_OK - If appending child element fails
*
******************************************************************************/
static NAV_API_STATUS NAV_XML_AppendChildElementSanity(SYSTEMUTIL_XML_Node_t parent_node,
                                                       DOMString element_name,
                                                       SYSTEMUTIL_XML_Element_t *new_element)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_XML_AppendChildElementSanity");

    if((NULL == parent_node) || (NULL == element_name) || (NULL == new_element))
    {
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                            " Received invalid arguments at NAV_XML_AppendChildElementSanity()"));
        nav_status = NAV_STATUS_NOT_OK;
    }
    return nav_status;
}

static SYSTEMUTIL_XML_Element_t NAV_XML_GetNewElement(SYSTEMUTIL_XML_Node_t parent_node, DOMString element_name)
{
    SYSTEMUTIL_XML_Element_t new_element_node = NULL;
    SYSTEMUTIL_XML_Document_t parent_doc = NULL;
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;

    NAV_LOG_DECLARE_FUNCTION("NAV_XML_GetNewElement");

    parent_doc = SYSTEMUTIL_XML_Node_getOwnerDocument(parent_node);
    sys_status = SYSTEMUTIL_XML_Document_createElement(parent_doc, element_name, &new_element_node);
    if(!SYSTEM_STATUS_IS_OK(sys_status))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to create Element Node for Doc[error:0x%x]",sys_status));
        new_element_node = NULL;
    }

    return new_element_node;
}

NAV_API_STATUS NAV_XML_AppendNewChildElement(SYSTEMUTIL_XML_Node_t parent_node, DOMString element_name,
                                             SYSTEMUTIL_XML_Element_t *new_element)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMUTIL_XML_Element_t new_element_node = NULL;

    if(NAV_STATUS_OK == NAV_XML_AppendChildElementSanity(parent_node,element_name, new_element))
    {
        new_element_node = NAV_XML_GetNewElement(parent_node, element_name);
        if(NULL != new_element_node)
        {
            sys_status = SYSTEMUTIL_XML_Node_appendChild(parent_node,(SYSTEMUTIL_XML_Node_t)new_element_node);
            if(SYSTEM_STATUS_IS_OK(sys_status))
            {
                *new_element = new_element_node;
                nav_status = NAV_STATUS_OK;
            }
            else
            {
                SYSTEMUTIL_XML_Element_free(new_element_node);
            }
        }
    }

    return nav_status ;
}
/******************************************************************************
*
*  Function Name : NAV_XML_AppendNewTextNode
*
******************************************************************************/
/*!
*  \brief   This function appends a text node to an existing element node
*
*  \param[in]:
*
*  \return    NAV_API_STATUS:
*                  - NAV_STATUS_OK - If appending child element is success
*                  - NAV_STATUS_NOT_OK - If appending child element fails
*
******************************************************************************/
static NAV_API_STATUS NAV_XML_AppendTextNodeSanity(SYSTEMUTIL_XML_Element_t parent_node,
                                                   DOMString text)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;

    if((NULL == parent_node) || (NULL == text))
    {
        nav_status = NAV_STATUS_NOT_OK;
    }

    return nav_status;
}

static SYSTEMUTIL_XML_Node_t NAV_XML_GetTextNode(SYSTEMUTIL_XML_Element_t parent_node, DOMString text)
{
    SYSTEMUTIL_XML_Document_t owner_document = NULL;
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMUTIL_XML_Node_t text_node = NULL;
    NAV_LOG_DECLARE_FUNCTION("NAV_XML_GetTextNode");

    owner_document = SYSTEMUTIL_XML_Node_getOwnerDocument((SYSTEMUTIL_XML_Node_t)parent_node);
    sys_status = SYSTEMUTIL_XML_Document_createTextNode(owner_document, text, &text_node);
    if( ! SYSTEM_STATUS_IS_OK(sys_status))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Failed to create Text node[error:0x%x]", sys_status));
        text_node = NULL;
    }
    return text_node;
}

NAV_API_STATUS NAV_XML_AppendNewTextNode(SYSTEMUTIL_XML_Element_t parent_node, DOMString text)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMUTIL_XML_Text_t text_node = NULL;

    if(NAV_STATUS_OK == NAV_XML_AppendTextNodeSanity(parent_node, text))
    {
        text_node = (SYSTEMUTIL_XML_Text_t)NAV_XML_GetTextNode(parent_node, text);
        if(NULL != text_node)
        {
            sys_status = SYSTEMUTIL_XML_Node_appendChild((SYSTEMUTIL_XML_Node_t)parent_node, (SYSTEMUTIL_XML_Node_t)text_node);
            if(SYSTEM_STATUS_IS_OK(sys_status))
            {
                nav_status = NAV_STATUS_OK;
            }
            else
            {
               SYSTEMUTIL_XML_Node_free((SYSTEMUTIL_XML_Node_t)text_node);
            }
        }
    }

    return nav_status ;
}

static NAV_API_STATUS NAV_XML_AppendChildParamSanity(SYSTEMUTIL_XML_Node_t parent_node,
                                                    DOMString element_name, DOMString text)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_LOG_DECLARE_FUNCTION("NAV_XML_AppendChildParamSanity");

    if((NULL == parent_node) || (NULL == element_name) || (NULL == text))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
            "Received invalid arguments at NAV_XML_AppendChildParamSanity()"));
        nav_status = NAV_STATUS_NOT_OK;
    }
    return nav_status;
}

static SYSTEMUTIL_XML_Element_t NAV_XML_AppendElemTextNodeHdlr(SYSTEMUTIL_XML_Node_t parent_node,
                                                    DOMString element_name, DOMString text)
{
    SYSTEMUTIL_XML_Element_t new_element_node = NULL;
    if(NAV_STATUS_OK == NAV_XML_AppendNewChildElement(parent_node, element_name, &new_element_node))
    {
        if(NAV_STATUS_OK != NAV_XML_AppendNewTextNode(new_element_node, text))
            SYSTEMUTIL_XML_Element_free(new_element_node);
    }
    return new_element_node;
}

/******************************************************************************
*
*  Function Name : NAV_XML_AppendChildElementAndTextNode
*
******************************************************************************/
/*!
*  \brief   This function appends a child element and text node to given parent node
*
*  \param[in]:
*
*  \return    NAV_API_STATUS:
*                  - NAV_STATUS_OK - If appending child element is success
*                  - NAV_STATUS_NOT_OK - If appending child element fails
*
******************************************************************************/
NAV_API_STATUS NAV_XML_AppendChildElementAndTextNode(SYSTEMUTIL_XML_Node_t parent_node,
                                                    DOMString element_name, DOMString text,
                                                    SYSTEMUTIL_XML_Element_t *new_element)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    SYSTEMUTIL_XML_Element_t new_element_node = NULL;

    if(NAV_STATUS_OK == NAV_XML_AppendChildParamSanity(parent_node,element_name, text))
    {
        new_element_node = NAV_XML_AppendElemTextNodeHdlr(parent_node, element_name, text);
        if(NULL != new_element_node)
        {
            if(NULL != new_element)
                *new_element = new_element_node;

            nav_status = NAV_STATUS_OK;
        }
    }
    return nav_status ;
}


/******************************************************************************
*
*  Function Name : NAV_XML_ConvertDocToString
*
******************************************************************************/
/*!
*  \brief   This function converts the Systemutil XML Document to String format
*
*  \param[in]: SYSTEMUTIL_XML_Document_t : XML Document pointer
*
*  \return    NAV_UBYTE * pointer: Pointer to converted string on success
*             NULL : On failure of conversion
*
******************************************************************************/
NAV_UBYTE * NAV_XML_ConvertDocToString(SYSTEMUTIL_XML_Document_t xml_doc)
{
    return ((NAV_UBYTE *) SYSTEMUTIL_XML_DocumenttoString(xml_doc, f_nav_xml_context));
}


/******************************************************************************
*
*  Function Name : NAV_XML_FreeDOMString
*
******************************************************************************/
/*!
*  \brief   This function converts the Systemutil XML Document to String format
*
*  \param[in]: SYSTEMUTIL_XML_Document_t : XML Document pointer
*
*  \return    NAV_UBYTE * pointer: Pointer to converted string on success
*             NULL : On failure of conversion
*
******************************************************************************/
void NAV_XML_FreeDOMString(DOMString string)
{
    SYSTEMUTIL_XML_FreeDOMString(string, f_nav_xml_context);
}

/******************************************************************************
*
*  Function Name : NAV_XML_ConvertStringToDoc
*
******************************************************************************/
/*!
*  \brief   This function converts the string/buffer to XML Document
*
*  \param[in]: NAV_UBYTE *: Pointer to buffer
*  \param[out]: SYSTEMUTIL_XML_Document_t : Pointer to XML Document
*               NULL                      : On failure of conversion
*
*  \return
*           NAV_STATUS_OK : On success
*           NAV_STATUS_NOT_OK : On failure
******************************************************************************/
NAV_API_STATUS NAV_XML_ConvertStringToDoc(NAV_UBYTE *doc_str, SYSTEMUTIL_XML_Document_t *xml_doc)
{
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_OK;
    NAV_API_STATUS nav_status = NAV_STATUS_OK;

    NAV_LOG_DECLARE_FUNCTION("NAV_XML_ConvertStringToDoc");

    sys_status = SYSTEMUTIL_XML_ParseBuffer((const NAV_UBYTE *) doc_str, xml_doc, f_nav_xml_context);
    if(SYSTEMUTIL_STATUS_OK != sys_status)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                         " Failed to convert Document string to XML Doc format [error:0x%x]", sys_status));
        nav_status = NAV_STATUS_NOT_OK;
    }

    return nav_status;
}

 /******************************************************************************
 *
 *  Function Name : NAV_XML_GetFirstDocumentItem
 *
 ******************************************************************************/
 /*!
 *  \brief  : This function parses through the XML doc and returns the text node value
 *            corresponding to given item entry.
 *      NOTE: Caller of this function should free the memory for 'ret_string' after usage
 *
 *  \param[in]: SYSTEMUTIL_XML_Document_t: Source document in which item to be searched.
 *  \param[in]: const char * : Item string to be searched
 *
 *  \return  Returns the pointer of the string found in the XML document.
 *
 ******************************************************************************/
static void NAV_XML_FreeNodeList(SYSTEMUTIL_XML_NodeList_t node_list)
{
    if(NULL != node_list)
    {
        SYSTEMUTIL_XML_NodeList_free(node_list);
    }
}

NAV_UBYTE* NAV_XML_GetFirstDocumentItem(SYSTEMUTIL_XML_Document_t doc, const char *item )
{
    SYSTEMUTIL_XML_NodeList_t node_list = NULL;
    SYSTEMUTIL_XML_Node_t text_node = NULL;
    SYSTEMUTIL_XML_Node_t element_node = NULL;
    DOMString tmp_string = NULL;
    NAV_UBYTE *ret_string = NULL;

    node_list = SYSTEMUTIL_XML_Document_getElementsByTagName( doc, (const NAV_UBYTE *)item );
    element_node = SYSTEMUTIL_XML_NodeList_item( node_list, 0 );
    text_node = SYSTEMUTIL_XML_Node_getFirstChild( element_node );
    tmp_string = (NAV_UBYTE *)SYSTEMUTIL_XML_Node_getNodeValue( text_node );

    if(NULL != tmp_string)
    {
        ret_string = (NAV_UBYTE *) NAV_PORT_malloc(NAV_STRLEN(tmp_string) + 1);
        if(NULL != ret_string)
        {
            NAV_STRCPY(ret_string, tmp_string);
        }
    }
    NAV_XML_FreeNodeList(node_list);
    return ret_string;
}



 /*******************************************************************************
  *
  *  Function Name :   NAV_XML_FreeCallbackMemory
  *
  *******************************************************************************/
 /*!
  *  \brief    :
  *
  *  \param[in]: void *: Memory pointer whose pointing memory to be freed.
  *
  *  \return   : NONE
  *
  *******************************************************************************/
 void NAV_XML_FreeCallbackMemory(NAV_UBYTE * ptr)
 {
    (void)NAV_XML_MemoryFree((void *)ptr);
 }

