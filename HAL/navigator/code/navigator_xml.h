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
 *  Project Name        : NAVIGATOR
 *  Task/Module Name    :
 *  File Name           :
 *  Author              :
 *  Originated          :
 *
 *  Description         :
 *                      :
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/

#ifndef NAV_XML_H_INCLUDED
#define NAV_XML_H_INCLUDED

#include "systemutil_ctx.h"
#include "systemutil_xml.h"

#define NAV_XML_ATTR_NS_NAME_STR        "xmlns:u"
#define NAV_XML_ATTR_NS_CDS_VALUE_STR   "urn:schemas-upnp-org:service:ContentDirectory:1"
#define NAV_XML_ATTR_NS_MDS_VALUE_STR   "urn:tversity.com:service:X_TVersity_Metadata:1"

#if defined(MRDVR_SRS_CLIENT)
#define NAV_XML_ATTR_NS_SRS_VALUE_STR   "urn:schemas-upnp-org:service:ScheduledRecording:2"
#define NAV_NSURI_AV_SRS                "urn:schemas-upnp-org:av:srs"
/** Namespace URI for XML Schema Instance Document schema */
#define NAV_NSURI_XSI_SCHEMA            "http://www.w3.org/2001/XMLSchema-instance"
#define NAV_SRS_SCHEMA_LOC              "urn:schemas-upnp-org:av:srs "           \
                                        "http://www.upnp.org/schemas/av/srs.xsd"
#define NAV_VX_SCHEMA                   "urn:schemas-nds-com:metadata-1-0"
#endif /* MRDVR_SRS_CLIENT */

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
NAV_API_STATUS NAV_XML_CreateContext(void);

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
NAV_API_STATUS NAV_XML_ContextDestroy(void);

#if 0
/******************************************************************************
*
*  Function Name : NAV_ThreadCreate
*
******************************************************************************/
/*!
*  \brief   This function is used to create Navigator Thread using Systemutil interfaces
*
*  \param[in]:
*
*  \return    NAV_API_STATUS:
*                  - NAV_STATUS_OK - Thread creation is successful
*                  - NAV_STATUS_NOT_OK - Thread creation failed
*
******************************************************************************/
NAV_API_STATUS NAV_ThreadCreate(SYSTEMUTIL_THR_Thread_t* nav_thread,
                                    const char* thread_name,
                                    void* (*start_routine) (void* arg),
                                    void* thread_arg);

#endif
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
SYSTEMUTIL_CTX_Context NAV_XML_GetContextHandle(void);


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
NAV_API_STATUS NAV_XML_CreateDocument(SYSTEMUTIL_XML_Document_t * xml_doc);


/******************************************************************************
*
*  Function Name : NAV_XML_DestroyDocument
*
******************************************************************************/
/*!
*  \brief   This function destroys an XML Document using Systemutil interfaces
*
*  \param[in]: SYSTEMUTIL_XML_Document_t *: Pointer to hold XML Document reference
*
******************************************************************************/
void NAV_XML_DestroyDocument(SYSTEMUTIL_XML_Document_t xml_doc);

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
NAV_API_STATUS NAV_XML_AppendNewTextNode(SYSTEMUTIL_XML_Element_t parent_node,
                                         DOMString text);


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
NAV_API_STATUS NAV_XML_AppendNewChildElement(SYSTEMUTIL_XML_Node_t parent_node,
                                             DOMString element_name,
                                             SYSTEMUTIL_XML_Element_t *new_element);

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
                                                    DOMString element_name,
                                                    DOMString text, SYSTEMUTIL_XML_Element_t *new_element);

/******************************************************************************
*
*  Function Name : NAV_XML_AppendNewChildElementNS
*
******************************************************************************/
/*!
*  \brief   This function appends a new child element to given parent node with NS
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
                                               SYSTEMUTIL_XML_Element_t *new_element);


NAV_API_STATUS NAV_XML_SetAttribute(SYSTEMUTIL_XML_Node_t element_node,
                                    const DOMString attr_name,
                                    const DOMString attr_value);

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
NAV_UBYTE * NAV_XML_ConvertDocToString(SYSTEMUTIL_XML_Document_t xml_doc);



void NAV_XML_FreeDOMString(DOMString string);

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

NAV_API_STATUS NAV_XML_ConvertStringToDoc(NAV_UBYTE * doc_str, SYSTEMUTIL_XML_Document_t *xml_doc);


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
NAV_UBYTE* NAV_XML_GetFirstDocumentItem(SYSTEMUTIL_XML_Document_t doc, const char *item );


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
 void NAV_XML_FreeCallbackMemory(NAV_UBYTE * ptr);

SYSTEMUTIL_XML_Document_t NAV_XML_CloneDocument(SYSTEMUTIL_XML_Document_t xml_doc);

#endif /* NAV_XML_H_INCLUDED */
