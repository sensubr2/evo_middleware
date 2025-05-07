#ifndef _SYSTEMUTIL_XML_PRIVATE_H_
#define _SYSTEMUTIL_XML_PRIVATE_H_


/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/
#include <stdio.h>
#include <stdbool.h>
#include <assert.h>

#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_ctx_private.h"


/******************************************************************************/
/*** D E F I N I T I O N S ****************************************************/
/******************************************************************************/
#ifndef DOMString
#define DOMString   uint8_t *
#endif

#ifndef TRUE
#define TRUE true
#endif

#ifndef FALSE
#define FALSE false
#endif

//typedef bool BOOL;

/******************************************************************************/
/*** E N U M S*****************************************************************/
/******************************************************************************/
/*!
 * @enum _SYSTEMUTIL_XML_NODE_TYPE
 * @brief Node types.
 */
enum _SYSTEMUTIL_XML_NODE_TYPE
{
    SYSTEMUTIL_XML_NODE_INVALID_EVENT_UNDEF   = 0U,
    eINVALID_NODE                             = 1U,
    eELEMENT_NODE                             = 2U,
    eATTRIBUTE_NODE                           = 3U,
    eTEXT_NODE                                = 4U,
    eCDATA_SECTION_NODE                       = 5U,
    eENTITY_REFERENCE_NODE                    = 6U,
    eENTITY_NODE                              = 7U,
    ePROCESSING_INSTRUCTION_NODE              = 8U,
    eCOMMENT_NODE                             = 9U,
    eDOCUMENT_NODE                            = 10U,
    eDOCUMENT_TYPE_NODE                       = 11U,
    eDOCUMENT_FRAGMENT_NODE                   = 12U,
    eNOTATION_NODE                            = 13U,
    SYSTEMUTIL_XML_NODE_LAST_VALUE            = 14U
};

typedef enum 
{   /* see DOM spec */
    IXML_INDEX_SIZE_ERR                 = 1,
    IXML_DOMSTRING_SIZE_ERR             = 2,
    IXML_HIERARCHY_REQUEST_ERR          = 3,
    IXML_WRONG_DOCUMENT_ERR             = 4,
    IXML_INVALID_CHARACTER_ERR          = 5,
    IXML_NO_DATA_ALLOWED_ERR            = 6,
    IXML_NO_MODIFICATION_ALLOWED_ERR    = 7,
    IXML_NOT_FOUND_ERR                  = 8,
    IXML_NOT_SUPPORTED_ERR              = 9,
    IXML_INUSE_ATTRIBUTE_ERR            = 10,
    IXML_INVALID_STATE_ERR              = 11,
    IXML_SYNTAX_ERR                     = 12,
    IXML_INVALID_MODIFICATION_ERR       = 13,
    IXML_NAMESPACE_ERR                  = 14,
    IXML_INVALID_ACCESS_ERR             = 15,

    IXML_SUCCESS                        = 0,
    IXML_NO_SUCH_FILE                   = 101,
    IXML_INSUFFICIENT_MEMORY            = 102,
    IXML_FILE_DONE                      = 104,
    IXML_INVALID_PARAMETER              = 105,
    IXML_FAILED                         = 106,
    IXML_INVALID_ITEM_NUMBER            = 107,
    
    SYSTEMUTIL_XML_INVALID_OBJECT       = 201

} SYSTEMUTIL_XML_ERRORCODE;


/******************************************************************************/
/*** T Y P E  D E F I N I T I O N S *******************************************/
/******************************************************************************/

/** @name XML Private Data structures.
 * NOTE : The fields of these structures should not be accessed directly.
 * The client should use SYSTEMUTIL_XML APIs to manipulate them.
 **/


/*!
 * @struct _SYSTEMUTIL_XML_Node
 * @brief Basic structure for an xml doc.
 */
struct _SYSTEMUTIL_XML_Node
{
      DOMString       nodeName;                             /*!< Name of the node */
      DOMString       nodeValue;                            /*!< Value of the node */
      enum _SYSTEMUTIL_XML_NODE_TYPE  nodeType;             /*!< Type of the node */
      DOMString       namespaceURI;                         /*!< URI of the namespace */
      DOMString       prefix;                               /*!< prefix */
      DOMString       localName;                            /*!< localName */
      bool            readOnly;                             /*!< readOnly mode */

      struct _SYSTEMUTIL_XML_Node         *parentNode;      /*!< Pointer to the Parent node */
      struct _SYSTEMUTIL_XML_Node         *firstChild;      /*!< Pointer to the first child node */
      struct _SYSTEMUTIL_XML_Node         *prevSibling;     /*!< Pointer to the previous sibling node */
      struct _SYSTEMUTIL_XML_Node         *nextSibling;     /*!< Pointer to the next Sibling node */
      struct _SYSTEMUTIL_XML_Node         *firstAttr;       /*!< Pointer to the First attribute node */
      struct _SYSTEMUTIL_XML_Document     *ownerDocument;   /*!< Pointer to the document node */
      SYSTEMUTIL_CTX_Context ctx;                           /*!< Context */
};

/*!
 * @def #SYSTEMUTIL_XML_NODE_OPAQUE_TYPE
 */
#define SYSTEMUTIL_XML_NODE_OPAQUE_TYPE struct _SYSTEMUTIL_XML_Node


/*!
 * @struct _SYSTEMUTIL_XML_Document
 * @brief Structure for an xml document
 */
struct _SYSTEMUTIL_XML_Document
{
      struct _SYSTEMUTIL_XML_Node    n;                     /*!< All added fields MUST be inserted after 'n' to allow the cast from doc to node. */
      SYSTEMUTIL_THR_Mutex_t tDocMutex;                     /*!< Mutex on the document */
};

/*!
 * @def #SYSTEMUTIL_XML_DOCUMENT_OPAQUE_TYPE
 */
#define SYSTEMUTIL_XML_DOCUMENT_OPAQUE_TYPE struct _SYSTEMUTIL_XML_Document


/*!
 * @struct _SYSTEMUTIL_XML_CDATASection
 * @brief Structure for a CDATA section.
 */
struct _SYSTEMUTIL_XML_CDATASection
{
      struct _SYSTEMUTIL_XML_Node    n;                     /*!< Node representing the CDATASection */
};

/*!
 * @def #SYSTEMUTIL_XML_CDATASECTION_OPAQUE_TYPE
 */
#define SYSTEMUTIL_XML_CDATASECTION_OPAQUE_TYPE struct _SYSTEMUTIL_XML_CDATASection


/*!
 * @struct _SYSTEMUTIL_XML_Element
 * @brief Structure for an Element.
 */
struct _SYSTEMUTIL_XML_Element
{
      struct _SYSTEMUTIL_XML_Node   n;                      /*!< Node representing the Element */
      DOMString   tagName;                                  /*!< Name of the element */
};

/*!
 * @def #SYSTEMUTIL_XML_ELEMENT_OPAQUE_TYPE
 */
#define SYSTEMUTIL_XML_ELEMENT_OPAQUE_TYPE struct _SYSTEMUTIL_XML_Element


/*!
 * @struct _SYSTEMUTIL_XML_Attr
 * @brief Structure for an attribute
 */
struct _SYSTEMUTIL_XML_Attr
{
      struct _SYSTEMUTIL_XML_Node   n;                     /*!< Node representing the Attribute */
      bool        specified;                               /*!< Specified */
      struct _SYSTEMUTIL_XML_Node   *ownerElement;         /*!< Pointer to the document node */
};

/*!
 * @def #SYSTEMUTIL_XML_ATTR_OPAQUE_TYPE
 */
#define SYSTEMUTIL_XML_ATTR_OPAQUE_TYPE struct _SYSTEMUTIL_XML_Attr


/*!
 * @struct _SYSTEMUTIL_XML_Text
 * @brief Structure for a text.
 */
struct _SYSTEMUTIL_XML_Text
{
      struct _SYSTEMUTIL_XML_Node   n;                     /*!< Node representing the Text */
};

/*!
 * @def #SYSTEMUTIL_XML_TEXT_OPAQUE_TYPE
 */
#define SYSTEMUTIL_XML_TEXT_OPAQUE_TYPE struct _SYSTEMUTIL_XML_Text


/*!
 * @struct _SYSTEMUTIL_XML_NodeList
 * @brief Structure for a list of nodes.
 */
struct _SYSTEMUTIL_XML_NodeList
{
      struct _SYSTEMUTIL_XML_Node     *nodeItem;          /*!< Pointer to a node in the node list */
      struct _SYSTEMUTIL_XML_NodeList *next;              /*!< Next node in the node list */
      SYSTEMUTIL_CTX_Context ctx;                         /*!< Context */
};

/*!
 * @def #SYSTEMUTIL_XML_NODELIST_OPAQUE_TYPE
 */
#define SYSTEMUTIL_XML_NODELIST_OPAQUE_TYPE struct _SYSTEMUTIL_XML_NodeList


/*!
 * @struct _SYSTEMUTIL_XML_NamedNodeMap
 * @brief Structure for a node map.
 */
struct _SYSTEMUTIL_XML_NamedNodeMap
{
      struct _SYSTEMUTIL_XML_Node           *nodeItem;   /*!< Pointer to a node in the map */
      struct _SYSTEMUTIL_XML_NamedNodeMap   *next;       /*!< Next node in the map */
      SYSTEMUTIL_THR_Mutex_t tNodeMapMutex;              /*!< Mutex on the map */
      SYSTEMUTIL_CTX_Context ctx;                        /*!< Context */
};

/*!
 * @def #SYSTEMUTIL_XML_NAMEDNODEMAP_OPAQUE_TYPE
 */
#define SYSTEMUTIL_XML_NAMEDNODEMAP_OPAQUE_TYPE struct _SYSTEMUTIL_XML_NamedNodeMap

#endif /* _SYSTEMUTIL_XML_PRIVATE_H_ */
