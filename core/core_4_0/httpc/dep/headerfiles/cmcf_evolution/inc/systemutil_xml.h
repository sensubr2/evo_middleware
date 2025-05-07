/* SYSTEMUTIL XML Interface File */

#ifndef SYSTEMUTIL_XML_H_
#define SYSTEMUTIL_XML_H_

/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/

#include <limits.h>
#include <stdint.h>

#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_xml_private.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
  * @addtogroup SYSTEMUTIL
  *
  * \{
  */

/** \defgroup SYSTEMUTIL_XML

  */


/** \addtogroup SYSTEMUTIL_XML
  *
  * The SYSTEMUTIL_XML sub library is a DOM XML Editor/Parser set of API wrappers 
  * that has been imported from UPNP/iXML.  SYSTEMUTIL_XML supports the standard 
  * Document Object Model (DOM) level 2 interfaces.
  *
  * \{
  */

/******************************************************************************/
/***************************** D E F I N I T I O N S **************************/
/******************************************************************************/
/*!
 * @def #SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE
 */
#define     SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE        ((SYSTEMUTIL_XML_Document_t) (NULL))

/*!
 * @def #SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE
 */
#define     SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE       ((SYSTEMUTIL_XML_Node_t) (NULL))

/*!
 * @def #SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE
 */
#define     SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE    ((SYSTEMUTIL_XML_Element_t) (NULL))

/*!
 * @def #SYSTEMUTIL_XML_ATTR_ILLEGAL_VALUE
 */
#define     SYSTEMUTIL_XML_ATTR_ILLEGAL_VALUE       ((SYSTEMUTIL_XML_Attr_t) (NULL))

/*!
 * @def #SYSTEMUTIL_XML_TEXT_ILLEGAL_VALUE
 */
#define     SYSTEMUTIL_XML_TEXT_ILLEGAL_VALUE       ((SYSTEMUTIL_XML_Text_t) (NULL))

/*!
 * @def #SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE
 */
#define     SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE   ((SYSTEMUTIL_XML_NodeList_t) (NULL))

/*!
 * @def #SYSTEMUTIL_XML_NODEMAP_ILLEGAL_VALUE
 */
#define     SYSTEMUTIL_XML_NODEMAP_ILLEGAL_VALUE    ((SYSTEMUTIL_XML_NamedNodeMap_t) (NULL))


/*================================================================
 * @brief DOM node type
 *=================================================================*/
typedef enum _SYSTEMUTIL_XML_NODE_TYPE SYSTEMUTIL_XML_NODE_TYPE;

/*================================================================
 * @brief DOM data structures
 *=================================================================*/
typedef     SYSTEMUTIL_XML_DOCUMENT_OPAQUE_TYPE *       SYSTEMUTIL_XML_Document_t;

typedef     SYSTEMUTIL_XML_NODE_OPAQUE_TYPE *           SYSTEMUTIL_XML_Node_t;

typedef     SYSTEMUTIL_XML_ELEMENT_OPAQUE_TYPE  *       SYSTEMUTIL_XML_Element_t;

typedef     SYSTEMUTIL_XML_ATTR_OPAQUE_TYPE *           SYSTEMUTIL_XML_Attr_t;

typedef     SYSTEMUTIL_XML_TEXT_OPAQUE_TYPE *           SYSTEMUTIL_XML_Text_t;

typedef     SYSTEMUTIL_XML_NODELIST_OPAQUE_TYPE *       SYSTEMUTIL_XML_NodeList_t;

typedef     SYSTEMUTIL_XML_NAMEDNODEMAP_OPAQUE_TYPE *   SYSTEMUTIL_XML_NamedNodeMap_t;


/** @name SYSTEMUTIL DOM Interfaces
 *
 * The Document Object Model consists of a set of objects and interfaces
 * for accessing and manipulating documents.  SYSTEMUTIL_XML does not implement all
 * the interfaces documented in the DOM2-Core recommendation but defines
 * a subset of the most useful interfaces.  A description of the supported
 * interfaces and methods is presented in this section.
 *
 */

/*================================================================
 * @brief Interface XML APIs
 *=================================================================*/
/**  Initializes the SYSTEMUTIL_XML library. This function must be called
 *  before any other API function can be called.  
 *
 *  This call is synchronous.
 *
 *  @return [#SYSTEMUTIL_STATUS_OK]   The operation completed successfully.
 **/
SYSTEM_STATUS SYSTEMUTIL_XML_Init(void);

/**  Terminates the SYSTEMUTIL_XML library. This function must be the last
 *  API function called. 
 *
 *  This call is synchronous.
 *
 *  @return [#SYSTEMUTIL_STATUS_OK]   The operation completed successfully.
 **/
SYSTEM_STATUS SYSTEMUTIL_XML_Term(void);
    

/*================================================================
 *   NODE interfaces
 *=================================================================*/
 
/**@name Interface NODE
 * The #SYSTEMUTIL_XML_Node_t interface forms the primary datatype for all other DOM
 * objects. Every other interface is derived from this interface, inheriting its functionality.
 */

/*@{*/

 /** Returns the name of the #SYSTEMUTIL_XML_Node_t, depending on what type of
   *  #SYSTEMUTIL_XML_Node_t it is, in a read-only string. 
   *
   *  @param [in] nodeptr   Pointer to the node to retrieve the name.
   *
   *  @return [#DOMString]  Node name of the #SYSTEMUTIL_XML_Node_t node
   *  @return [#DOMString: NULL]    Given nodeptr argument is a NULL pointer.
   */

const DOMString
SYSTEMUTIL_XML_Node_getNodeName(SYSTEMUTIL_XML_Node_t nodeptr);


  /**  Returns the value of the #SYSTEMUTIL_XML_Node_t as a string.  Note that this string
   *  is not a copy and modifying it will modify the value of the #SYSTEMUTIL_XML_Node_t.
   *
   *  @param [in] nodeptr Pointer to the #SYSTEMUTIL_XML_Node_t to retrieve the value.
   *
   *  @return [#DOMString]  Node value of the #SYSTEMUTIL_XML_Node_t node.
   *  @return [#DOMString: NULL]  Given nodeptr argument is a NULL pointer.
   */

const DOMString
SYSTEMUTIL_XML_Node_getNodeValue(SYSTEMUTIL_XML_Node_t nodeptr);


  /**  Assigns a new value to a #SYSTEMUTIL_XML_Node_t.  The #newNodeValue string is
   *  duplicated and stored in the #SYSTEMUTIL_XML_Node_t so that the original does not
   *  have to persist past this call.
   *
   *  @param [in] nodeptr The #SYSTEMUTIL_XML_Node_t to which to assign a new value.
   *  @param [in] newNodeValue The new value of the #SYSTEMUTIL_XML_Node_t.
   *
   *  @return [#SYSTEMUTIL_STATUS_OK]  The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER]  The #nodeptr* is a NULL pointer.
   *  @return [#SYSTEMUTIL_STATUS_NULL_POINTER]  The #nodeptr->ctx* is a NULL pointer
   *  @return [#SYSTEMUTIL_STATUS_INVALID_OBJECT]  The #nodeptr->ctx* is not a valid 
   *            Systemutil context.
   *  @return [#SYSTEMUTIL_STATUS_NO_MEMORY]  Not enough free memory exists
   *            to complete this operation.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Node_setNodeValue(SYSTEMUTIL_XML_Node_t nodeptr, 
                                 const uint8_t *newNodeValue);

                                 
  /**  Retrieves the type of a #SYSTEMUTIL_XML_Node_t.
   *  The defined #SYSTEMUTIL_XML_Node_t constants
   *  are: [SYSTEMUTIL_XML_NODE_TYPE]
   *    #eELEMENT_NODE,
   *    #eATTRIBUTE_NODE,
   *    #eTEXT_NODE,
   *    #eCDATA_SECTION_NODE,
   *    #eENTITY_REFERENCE_NODE,
   *    #eENTITY_NODE,
   *    #ePROCESSING_INSTRUCTION_NODE,
   *    #eCOMMENT_NODE,
   *    #eDOCUMENT_NODE,
   *    #eDOCUMENT_TYPE_NODE,
   *    #eDOCUMENT_FRAGMENT_NODE,
   *    #eNOTATION_NODE
   *
   *  @param [in] nodeptr The #SYSTEMUTIL_XML_Node_t from which to retrieve the type.
   *
   *  @return [#SYSTEMUTIL_XML_NODE_TYPE]  An integer representing the type of the
   *          #SYSTEMUTIL_XML_Node_t.
   *  @return [#SYSTEMUTIL_XML_NODE_TYPE: eINVALID_NODE]  The nodeptr is not a valid pointer.   
   */

SYSTEMUTIL_XML_NODE_TYPE
SYSTEMUTIL_XML_Node_getNodeType(SYSTEMUTIL_XML_Node_t nodeptr);


  /**  Retrieves the parent #SYSTEMUTIL_XML_Node_t for a #SYSTEMUTIL_XML_Node_t.
   *
   *  @param [in] nodeptr The #SYSTEMUTIL_XML_Node_t from which to retrieve the parent.
   *
   *  @return [#SYSTEMUTIL_XML_Node_t]  A pointer to the parent #SYSTEMUTIL_XML_Node_t 
   *  @return [#SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE]  The nodeptr is a NULL pointer.
   */

SYSTEMUTIL_XML_Node_t
SYSTEMUTIL_XML_Node_getParentNode(SYSTEMUTIL_XML_Node_t nodeptr);


  /**  Retrieves the list of children of a #SYSTEMUTIL_XML_Node_t in a #SYSTEMUTIL_XML_NodeList_t
   *  structure.  If a #SYSTEMUTIL_XML_Node_t has no children, #SYSTEMUTIL_XML_Node_getChildNodes
   *  returns a #SYSTEMUTIL_XML_NodeList_t structure that contains no #SYSTEMUTIL_XML_Node_ts.
   *
   *  @param [in] nodeptr The #SYSTEMUTIL_XML_Node_t from which to retrieve the children.
   *
   *  @return [#SYSTEMUTIL_XML_NodeList_t] A #SYSTEMUTIL_XML_NodeList_t of the children of the #SYSTEMUTIL_XML_Node_t.
   *  @return [#SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE] The nodeptr is a NULL pointer.
   */

SYSTEMUTIL_XML_NodeList_t
SYSTEMUTIL_XML_Node_getChildNodes(SYSTEMUTIL_XML_Node_t nodeptr);


  /**  Retrieves the first child #SYSTEMUTIL_XML_Node_t of a #SYSTEMUTIL_XML_Node_t.
   *
   *  @param [in] nodeptr The #SYSTEMUTIL_XML_Node_t from which to retrieve the first child.
   *
   *  @return [#SYSTEMUTIL_XML_NodeList_t] A pointer to the first child #SYSTEMUTIL_XML_Node_t 
   *  @return [#SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE] The #SYSTEMUTIL_XML_Node_t does not have 
   *            any children OR nodeptr* is a NULL pointer.
   */

SYSTEMUTIL_XML_Node_t
SYSTEMUTIL_XML_Node_getFirstChild(SYSTEMUTIL_XML_Node_t nodeptr);


  /**  Retrieves the last child #SYSTEMUTIL_XML_Node_t of a #SYSTEMUTIL_XML_Node_t.
   *
   *  @param [in] nodeptr The #SYSTEMUTIL_XML_Node_t from which to retrieve the last child.
   *
   *  @return [#SYSTEMUTIL_XML_NodeList_t] A pointer to the last child #SYSTEMUTIL_XML_Node_t 
   *  @return [#SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE] The nodeptr is a NULL pointer.
   */

SYSTEMUTIL_XML_Node_t
SYSTEMUTIL_XML_Node_getLastChild(SYSTEMUTIL_XML_Node_t nodeptr);


  /**  Retrieves the sibling #SYSTEMUTIL_XML_Node_t immediately preceding this #SYSTEMUTIL_XML_Node_t.
   *
   *  @param [in] nodeptr The #SYSTEMUTIL_XML_Node_t for which to retrieve the previous sibling.
   *
   *  @return [#SYSTEMUTIL_XML_NodeList_t]  A pointer to the previous sibling #SYSTEMUTIL_XML_Node_t 
   *  @return [#SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE]  The nodeptr* is a NULL pointer i.e. if no 
   *            such #SYSTEMUTIL_XML_Node_t exists.
   */

SYSTEMUTIL_XML_Node_t
SYSTEMUTIL_XML_Node_getPreviousSibling(SYSTEMUTIL_XML_Node_t nodeptr);


  /**  Retrieves the sibling #SYSTEMUTIL_XML_Node_t immediately following this #SYSTEMUTIL_XML_Node_t.
   *
   *  @param [in] nodeptr nodeptr The #SYSTEMUTIL_XML_Node_t for which to retrieve the next sibling.
   *
   *  @return [#SYSTEMUTIL_XML_NodeList_t]  A pointer to the next sibling #SYSTEMUTIL_XML_Node_t 
   *  @return [#SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE]  The nodeptr* is a NULL pointer 
   */

SYSTEMUTIL_XML_Node_t
SYSTEMUTIL_XML_Node_getNextSibling(SYSTEMUTIL_XML_Node_t nodeptr);


  /**  Retrieves the attributes of a #SYSTEMUTIL_XML_Node_t, if it is an #SYSTEMUTIL_XML_Element_t node,
   *  in a #SYSTEMUTIL_XML_NamedNodeMap_t structure.
   *
   *  @param [in] nodeptr The #SYSTEMUTIL_XML_Node_t from which to retrieve the attributes.
   *
   *  @return [#SYSTEMUTIL_XML_NamedNodeMap_t]  A #SYSTEMUTIL_XML_NamedNodeMap_t of the attributes 
   *  @return [#SYSTEMUTIL_XML_NODEMAP_ILLEGAL_VALUE]  The nodeptr* is a NULL pointer. 
   */

SYSTEMUTIL_XML_NamedNodeMap_t
SYSTEMUTIL_XML_Node_getAttributes(SYSTEMUTIL_XML_Node_t nodeptr);


  /**  Retrieves the document object associated with this #SYSTEMUTIL_XML_Node_t.  This
   *  owner document #SYSTEMUTIL_XML_Node_t allows other #SYSTEMUTIL_XML_Node_ts to be created in the
   *  context of this document.  Note that #SYSTEMUTIL_XML_Document_t nodes do not have
   *  an owner document.
   *
   *  @param [in] nodeptr The #SYSTEMUTIL_XML_Node_t from which to retrieve the owner document.
   *
   *  @return [#SYSTEMUTIL_XML_Document_t]  A pointer to the owning #SYSTEMUTIL_XML_Document_t or
   *  @return [#SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE]  The nodeptr* is a NULL pointer i.e. if the 
   *        #SYSTEMUTIL_XML_Node_t does not have an owner.
   */

SYSTEMUTIL_XML_Document_t
SYSTEMUTIL_XML_Node_getOwnerDocument(SYSTEMUTIL_XML_Node_t nodeptr);


  /**  Retrieves the namespace URI for a #SYSTEMUTIL_XML_Node_t as a #DOMString.  Only
   *  #SYSTEMUTIL_XML_Node_ts of type #eELEMENT_NODE or #eATTRIBUTE_NODE can
   *  have a namespace URI.  #SYSTEMUTIL_XML_Node_ts created through the #SYSTEMUTIL_XML_Document_t
   *  interface will only contain a namespace if created using #SYSTEMUTIL_XML_Document_createElementNS.
   *
   *  @param [in] nodeptr The #SYSTEMUTIL_XML_Node_t for which to retrieve the namespace.
   *
   *  @return [#DOMString]  A #DOMString representing the URI of the namespace 
   *  @return [#DOMString: NULL]  The nodeptr is a NULL pointer.
   */

const DOMString
SYSTEMUTIL_XML_Node_getNamespaceURI(SYSTEMUTIL_XML_Node_t nodeptr);


  /**  Retrieves the namespace prefix, if present. The prefix is the name used 
   *  as an alias for the namespace URI for this element. Only #SYSTEMUTIL_XML_Node_ts
   *  of type #eELEMENT_NODE or #eATTRIBUTE_NODE can have a prefix. 
   *  #SYSTEMUTIL_XML_Node_ts created through the #SYSTEMUTIL_XML_Document_t interface will
   *  only contain a prefix if created using #SYSTEMUTIL_XML_Document_createElementNS.
   *
   *  @param [in] nodeptr The #SYSTEMUTIL_XML_Node_t from which to retrieve the prefix.
   *
   *  @return [#DOMString] A #DOMString representing the namespace prefix
   *  @return [#DOMString: NULL] The nodeptr is a NULL pointer.
   */

const DOMString
SYSTEMUTIL_XML_Node_getPrefix(SYSTEMUTIL_XML_Node_t nodeptr);


  /**  Retrieves the local name of a #SYSTEMUTIL_XML_Node_t, if present.   
   *  The local name is the tag name without the namespace prefix. Only 
   *  #SYSTEMUTIL_XML_Node_ts of type #eELEMENT_NODE or #eATTRIBUTE_NODE can 
   *  have a local name.
   *  #SYSTEMUTIL_XML_Node_ts created through the #SYSTEMUTIL_XML_Document_t 
   *  interface will only contain a local name if created using 
   *  #SYSTEMUTIL_XML_Document_createElementNS.
   *
   *  @param [in] nodeptr The #SYSTEMUTIL_XML_Node_t from which to retrieve the local name.
   *
   *  @return [#DOMString] A #DOMString representing the local name of the #SYSTEMUTIL_XML_Element_t 
   *  @return [#DOMString: NULL] The nodeptr is a NULL pointer.
   */

const DOMString
SYSTEMUTIL_XML_Node_getLocalName(SYSTEMUTIL_XML_Node_t nodeptr);


  /**  Inserts a new child #SYSTEMUTIL_XML_Node_t before the existing child 
   *  #SYSTEMUTIL_XML_Node_t. #refChild can be #NULL, which inserts #newChild at 
   *  the end of the list of children.  
   *  Note that the #SYSTEMUTIL_XML_Node_t (or #SYSTEMUTIL_XML_Node_ts) in #newChild 
   *  must already be owned by the owner document (or have no owner at all) of 
   *  #nodeptr for insertion.  
   *  If not, the #SYSTEMUTIL_XML_Node_t (or #SYSTEMUTIL_XML_Node_ts) must be imported 
   *  into the document using #SYSTEMUTIL_XML_Document_importSYSTEMUTIL_XML_Node_t.  
   *  If #newChild is already in the tree, it is removed first.
   *
   *  @param[in] nodeptr The parent of the #SYSTEMUTIL_XML_Node_t before which to 
   *            isert the new child.
   *  @param[in] newChild The #SYSTEMUTIL_XML_Node_t to insert into the tree.
   *  @param[in] refChild The reference child where the new #SYSTEMUTIL_XML_Node_t
   *            should be inserted. The new #SYSTEMUTIL_XML_Node_t will appear 
   *            directly before the reference child.
   *                
   *  @return [#SYSTEMUTIL_STATUS_OK] The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] Either #nodeptr or #newChild is #NULL.
   *  @return [#SYSTEMUTIL_STATUS_HIERARCHY_REQUEST_ERR] The type of the #SYSTEMUTIL_XML_Node_t
   *            does not allow children of the type of #newChild.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_OBJECT] #newChild has an owner document that 
   *            does not match the owner of #nodeptr.
   *  @return [#SYSTEMUTIL_STATUS_NOT_FOUND] #refChild is not a child of #nodeptr.
   *  @return [#SYSTEMUTIL_STATUS_BUSY] #nodeptr is a
   *            read-only #SYSTEMUTIL_XML_Node_t.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Node_insertBefore(SYSTEMUTIL_XML_Node_t nodeptr,
                                 SYSTEMUTIL_XML_Node_t newChild,
                                 SYSTEMUTIL_XML_Node_t refChild);
                                 
                                 
  /**  Replaces an existing child #SYSTEMUTIL_XML_Node_t with a new child 
   *  #SYSTEMUTIL_XML_Node_t in the list of children of a #SYSTEMUTIL_XML_Node_t.
   *  If #newChild is already in the tree, it will first be removed.
   *  #returnSYSTEMUTIL_XML_Node_t will contain the #oldChild #SYSTEMUTIL_XML_Node_t, 
   *  appropriately removed from the tree (i.e it  will no longer have an owner document).
   *
   *  @param[in] nodeptr The parent of the #SYSTEMUTIL_XML_Node_t which contains
   *            the child to replace.
   *  @param[in] newChild The child with which to replace #oldChild.
   *  @param[in] oldChild The child to replace with #newChild.
   *  @param[out] returnNode Pointer to a #SYSTEMUTIL_XML_Node_t to place 
   *            the removed #oldChild #SYSTEMUTIL_XML_Node_t.
   *
   *  @return [#SYSTEMUTIL_STATUS_OK] The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] Either #nodeptr,
   *            #newChild, or #oldChild is #NULL.
   *  @return [#SYSTEMUTIL_STATUS_HIERARCHY_REQUEST_ERR] The #newChild is not
   *            a type of #SYSTEMUTIL_XML_Node_t that can be inserted into this tree or
   *            #newChild is an ancestor of #nodePtr.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_OBJECT] #newChild was created from
   *            a different document than #nodeptr.
   *  @return [#SYSTEMUTIL_STATUS_NOT_FOUND] #oldChild is not a child of
   *            #nodeptr.
   *  @return [#SYSTEMUTIL_STATUS_BUSY] #nodeptr is a
   *            read-only #SYSTEMUTIL_XML_Node_t.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Node_replaceChild(SYSTEMUTIL_XML_Node_t nodeptr,
                                 SYSTEMUTIL_XML_Node_t newChild,
                                 SYSTEMUTIL_XML_Node_t oldChild,
                                 SYSTEMUTIL_XML_Node_t *returnNode);

                                 
  /**  Removes a child from the list of children of a #SYSTEMUTIL_XML_Node_t.
   *  return #SYSTEMUTIL_XML_Node_t will contain the #oldChild #SYSTEMUTIL_XML_Node_t,
   *  appropriately removed from the tree (i.e. it will no longer have an 
   *  owner document).
   *
   *  @param[in] nodeptr The parent of the child to remove.
   *  @param[in] oldChild The child #SYSTEMUTIL_XML_Node_t to remove.
   *  @param[out] returnNode Returned Node after removing
   *
   *  @return [#SYSTEMUTIL_STATUS_OK] The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] Either #nodeptr or
   *            #oldChild is NULL.
   *  @return [#SYSTEMUTIL_STATUS_NOT_FOUND] #oldChild is not among the
   *            children of #nodeptr.
   *  @return [#SYSTEMUTIL_STATUS_BUSY] #nodeptr is a
   *            read-only #SYSTEMUTIL_XML_Node_t.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Node_removeChild(SYSTEMUTIL_XML_Node_t nodeptr,     
                                SYSTEMUTIL_XML_Node_t oldChild,
                                SYSTEMUTIL_XML_Node_t *returnNode);

                                
  /**  Appends a child #SYSTEMUTIL_XML_Node_t to the list of children 
   *  of a #SYSTEMUTIL_XML_Node_t. If #newChild is already in the tree, it is removed first.
   *
   *  @param[in] nodeptr The parent of the child to append.
   *  @param[in] newChild The pointer to the child to append
   *
   *  @return [#SYSTEMUTIL_STATUS_OK] The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] Either #nodeptr or
   *            #newChild is #NULL.
   *  @return [#SYSTEMUTIL_STATUS_HIERARCHY_REQUEST_ERR] #newChild is of a type
   *            that cannot be added as a child of #nodeptr or
   *            #newChild is an ancestor of #nodeptr.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_OBJECT] #newChild was created from
   *            a different document than #nodeptr.
   *  @return [#SYSTEMUTIL_STATUS_BUSY] #nodeptr is a
   *            read-only #SYSTEMUTIL_XML_Node_t.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Node_appendChild(SYSTEMUTIL_XML_Node_t nodeptr,  
                                SYSTEMUTIL_XML_Node_t newChild);

                                
  /**  Queries whether or not a #SYSTEMUTIL_XML_Node_t has children.
   *
   *  @param[in] nodeptr The parent of the child to check.
   *  @param[out] has_child [BOOL] #TRUE if the #SYSTEMUTIL_XML_Node_t has one
   *            or more children otherwise #FALSE
   *
   *  @return #SYSTEMUTIL_STATUS_OK: The operation completed successfully.
   *  @return #SYSTEMUTIL_STATUS_INVALID_PARAMETER: The nodeptr* is a NULL pointer.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Node_hasChildNodes(SYSTEMUTIL_XML_Node_t nodeptr,
                                  bool *has_child);

                                  
  /**  Clones a #SYSTEMUTIL_XML_Node_t. The new #SYSTEMUTIL_XML_Node_t 
   *  does not have a parent. The #deep parameter controls whether the 
   *  subtree of the #SYSTEMUTIL_XML_Node_t is also cloned.  
   *  
   *  @param[in] nodeptr The #SYSTEMUTIL_XML_Node_t to clone.
   *  @param[in] deep #TRUE to clone the subtree also or #FALSE to clone only #nodeptr.
   *  @param[in] ctx The client context created by calling SYSTEMUTIL_CTX_ContextCreate()
   *
   *  @return [#SYSTEMUTIL_XML_Node_t]  A clone of #nodeptr 
   *  @return [#SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE]  The #nodeptr is a NULL pointer or
   *            #nodeptr->ctx / ctx is not a valid Systemutil ctx.
   */

SYSTEMUTIL_XML_Node_t
SYSTEMUTIL_XML_Node_cloneNode(SYSTEMUTIL_XML_Node_t nodeptr,
                              bool deep,
                              SYSTEMUTIL_CTX_Context ctx);

                              
  /**  Queries whether this #SYSTEMUTIL_XML_Node_t has attributes.  Note that only
   *  #SYSTEMUTIL_XML_Element_t nodes have attributes.
   *
   *  @param[in] nodeptr The #SYSTEMUTIL_XML_Node_t to query for attributes.
   *  @param[out] has_attribute Has attribute value TRUE or FALSE.
   *
   *  @return [#SYSTEMUTIL_STATUS_OK]  The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] The nodeptr is a NULL pointer.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Node_hasAttributes(SYSTEMUTIL_XML_Node_t nodeptr,
                                  bool * has_attribute);

                                  
  /**  Frees a #SYSTEMUTIL_XML_Node_t and all #SYSTEMUTIL_XML_Node_ts in its subtree.
   *
   *  @param[in] nodeptr The #SYSTEMUTIL_XML_Node_t to free.
   *
   *  @return [void] This function does not return a value.
   */

void
SYSTEMUTIL_XML_Node_free(SYSTEMUTIL_XML_Node_t nodeptr);

/*@}*/


/*================================================================
*   Attribute interfaces
*=================================================================*/

/**@name Interface ATTRIBUTE
 * The #SYSTEMUTIL_XML_Attr_t interface represents an attribute of an #SYSTEMUTIL_XML_Element_t.
 * The document type definition (DTD) or schema usually dictate the
 * allowable attributes and values for a particular element.  
 */
/*@{*/

  /**  Frees an #SYSTEMUTIL_XML_Attr_t node.
   *
   *  @param[in] attrNode The #SYSTEMUTIL_XML_Attr_t node to free.
   *
   *  @return [void] This function does not return a value.
   */

void
SYSTEMUTIL_XML_Attr_free(SYSTEMUTIL_XML_Attr_t attrNode);

/*@}*/

/*================================================================
*   Document interfaces
*=================================================================*/

/**@name Interface DOCUMENT
 * The #SYSTEMUTIL_XML_Document_t interface represents the entire XML document.
 * In essence, it is the root of the document tree and provides the
 * primary interface to the elements of the document.  
 */
/*@{*/

  /**  Initializes a #SYSTEMUTIL_XML_Document_t node.
   *
   *  @param[in] docptr The #SYSTEMUTIL_XML_Document_t node to initialize.
   *
   *  @return [void] This function does not return a value.
   */

void
SYSTEMUTIL_XML_Document_init(SYSTEMUTIL_XML_Document_t docptr);


  /**  Creates a new empty #SYSTEMUTIL_XML_Document_t node.  The
   *  #SYSTEMUTIL_XML_Document_createDocument API returns an error code
   *  describing the reason for the failure rather than just #NULL.
   *
   *  @param [in] ctx the client context created by calling SYSTEMUTIL_CTX_ContextCreate()
   *  @param [out] doc Pointer to a #SYSTEMUTIL_XML_Document_t where the new 
   *            object will be stored.
   *
   *  @return [#SYSTEMUTIL_STATUS_OK] The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] The #ctx is not a valid
   *            SystemUtil CTX
   *  @return [#SYSTEMUTIL_STATUS_NO_MEMORY] Not enough free memory exists
   *            to complete this operation.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Document_createDocument(SYSTEMUTIL_XML_Document_t *doc,
                                       SYSTEMUTIL_CTX_Context ctx);

                                       
  /**  Creates a new #SYSTEMUTIL_XML_Element_t node with the given tag name. 
   *  The new #SYSTEMUTIL_XML_Element_t node has a #nodeName of #tagName and
   *  the #localName, #prefix, and #namespaceURI set to #NULL.  To create an
   *  #SYSTEMUTIL_XML_Element_t with a namespace, see #SYSTEMUTIL_XML_Document_createElementNS.
   *
   *  @param [in] doc The owner #SYSTEMUTIL_XML_Document_t of the new node.
   *  @param [in] tagName The tag name of the new #SYSTEMUTIL_XML_Element_t node.
   *  @param [in] rtElement Pointer to an #SYSTEMUTIL_XML_Element_t where the 
   *            new object will be stored.
   *
   *  @return [#SYSTEMUTIL_STATUS_OK] The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] Either #doc or
   *            #tagName is #NULL.
   *  @return [#SYSTEMUTIL_STATUS_NO_MEMORY] Not enough free memory exists
   *            to complete this operation.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Document_createElement(SYSTEMUTIL_XML_Document_t doc,
                                      const DOMString tagName,
                                      SYSTEMUTIL_XML_Element_t *rtElement);

                                      
  /**  Creates a new #Text node with the given data.
   *   
   *  @param[in] doc The owner #SYSTEMUTIL_XML_Document_t of the new node.
   *  @param[in] data The data to associate with the new #Text node.
   *  @param[out] textNode A pointer to a #SYSTEMUTIL_XML_Node_t where the new object will be stored.
   *
   *  @return [#SYSTEMUTIL_STATUS_OK] The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] Either #doc or #data
   *            is #NULL.
   *  @return [#SYSTEMUTIL_STATUS_NO_MEMORY] Not enough free memory exists
   *            to complete this operation.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Document_createTextNode(SYSTEMUTIL_XML_Document_t doc,
                                       const DOMString data,
                                       SYSTEMUTIL_XML_Node_t *textNode );

                                           
  /**  Creates a new #SYSTEMUTIL_XML_Attr_t node with the given name.
   *
   *  @param[in] doc The owner #SYSTEMUTIL_XML_Document_t of the new node.
   *  @param[in] name The name of the new attribute.
   *  @param[out] attrNode A pointer to a #SYSTEMUTIL_XML_Attr_t where the new object will be stored.
   *
   *  @return [#SYSTEMUTIL_STATUS_OK] The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] Either #doc or #name
   *            is #NULL.
   *  @return [#SYSTEMUTIL_STATUS_NO_MEMORY] Not enough free memory exists
   *            to complete this operation.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Document_createAttribute(SYSTEMUTIL_XML_Document_t doc,
                                        const uint8_t *name,
                                        SYSTEMUTIL_XML_Attr_t *attrNode);


  /**  Returns a #SYSTEMUTIL_XML_NodeList_t of all #Elements that match the given
   *  tag name in the order in which they were encountered in a preorder traversal 
   *  of the #SYSTEMUTIL_XML_Document_t tree.
   *
   *  @param[in] doc The #SYSTEMUTIL_XML_Document_t to search.
   *  @param[in] tagName The tag name to find.
   *
   *  @return [#SYSTEMUTIL_XML_NodeList_t] A pointer to a #SYSTEMUTIL_XML_NodeList_t
   *        containing the matching items 
   *  @return [#SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE] The #doc pointer is a NULL pointer.
   *  @return [#SYSTEMUTIL_XML_NodeList_t: #NULL] The #tagName is a NULL pointer.
   */

SYSTEMUTIL_XML_NodeList_t
SYSTEMUTIL_XML_Document_getElementsByTagName(SYSTEMUTIL_XML_Document_t doc,     
                                             const DOMString tagName );

                                             
/* introduced in DOM level 2 */

  /**  Creates a new #SYSTEMUTIL_XML_Element_t node in the given qualified name and
   *  namespace URI.
   *
   *  @param[in] doc The owner #SYSTEMUTIL_XML_Document_t of the new node.
   *  @param[in] namespaceURI The namespace URI for the new #SYSTEMUTIL_XML_Element_t.
   *  @param[in] qualifiedName The qualified name of the new #SYSTEMUTIL_XML_Element_t.
   *  @param[out] rtElement A pointer to an #SYSTEMUTIL_XML_Element_t where the new object will be stored.
   *
   *  @return [#SYSTEMUTIL_STATUS_OK] The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] Either #doc,
   *            #namespaceURI, or #qualifiedName is #NULL.
   *  @return [#SYSTEMUTIL_STATUS_NO_MEMORY] Not enough free memory exists
   *            to complete this operation.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Document_createElementNS(SYSTEMUTIL_XML_Document_t doc,
                                        const DOMString namespaceURI,
                                        const DOMString qualifiedName,
                                        SYSTEMUTIL_XML_Element_t *rtElement);

                                        
  /**  Creates a new #SYSTEMUTIL_XML_Attr_t node with the given qualified name
   *  and namespace URI.
   *
   *  @param[in] doc The owner #SYSTEMUTIL_XML_Document_t of the new 
   *            #SYSTEMUTIL_XML_Attr_t.
   *  @param[in] namespaceURI The namespace URI for the attribute.
   *  @param[in] qualifiedName The qualified name of the attribute.
   *  @param[out] attrNode A pointer to an #SYSTEMUTIL_XML_Attr_t where the 
   *            new object will be stored.
   *
   *  @return [#SYSTEMUTIL_STATUS_OK]  The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER]  Either #doc,
   *            #namespaceURI, or #qualifiedName is #NULL.
   *  @return [#SYSTEMUTIL_STATUS_NO_MEMORY]  Not enough free memory exists
   *            to complete this operation.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Document_createAttributeNS(SYSTEMUTIL_XML_Document_t doc,
                                          const DOMString namespaceURI,
                                          const DOMString qualifiedName,
                                          SYSTEMUTIL_XML_Attr_t *attrNode);

                                          
  /**  Returns a #SYSTEMUTIL_XML_NodeList_t of #Elements that match the given
   *  local name and namespace URI in the order they are encountered
   *  in a preorder traversal of the #SYSTEMUTIL_XML_Document_t tree.  Either
   *  #namespaceURI or #localName can be the special #"*" character, which matches
   *  any namespace or any local name respectively.
   *
   *  @param[in] doc The #SYSTEMUTIL_XML_Document_t to search.
   *  @param[in] namespaceURI The namespace of the elements to find or #"*" to match any namespace.
   *  @param[in] localName The local name of the elements to find or #"*" to match any local name.
   *
   *  @return [#SYSTEMUTIL_XML_NodeList_t]  A pointer to a #SYSTEMUTIL_XML_NodeList_t containing the
   *            matching items 
   *  @return [#SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE]  Either #doc, #namespaceURI or #localName is 
   *            a NULL pointer.
   */

SYSTEMUTIL_XML_NodeList_t
SYSTEMUTIL_XML_Document_getElementsByTagNameNS(SYSTEMUTIL_XML_Document_t doc,          
                                               const DOMString namespaceURI,
                                               const DOMString localName);

                                               
  /**  Returns the #SYSTEMUTIL_XML_Element_t whose #ID matches that given id.
   *
   * @param[in] doc The owner #SYSTEMUTIL_XML_Document_t of the #SYSTEMUTIL_XML_Element_t.
   * @param[in] tagName The tag name of the #SYSTEMUTIL_XML_Element_t.
   *
   * @return [#SYSTEMUTIL_XML_Element_t] A pointer to the matching #SYSTEMUTIL_XML_Element_t 
   * @return [#SYSTEMUTIL_XML_ELEMENT_ILLEGAL_VALUE] Either #doc, #taglName is 
   *            a NULL pointer.
   */

SYSTEMUTIL_XML_Element_t
SYSTEMUTIL_XML_Document_getElementById(SYSTEMUTIL_XML_Document_t doc,         
                                       const DOMString tagName );

                                       
  /**  Frees a #SYSTEMUTIL_XML_Document_t object and all #SYSTEMUTIL_XML_Node_ts\
   *  associated with it. Any #SYSTEMUTIL_XML_Node_ts extracted via any other 
   *  interface function, 
   *  e.g.
   *  #SYSTEMUTIL_XML_Document_GetElementById, become invalid after this call unless
   *  explicitly cloned.
   *
   *  @param[in] doc The #SYSTEMUTIL_XML_Document_t to free.
   *
   *  @return [void] This function does not return a value.
   */

void
SYSTEMUTIL_XML_Document_free(SYSTEMUTIL_XML_Document_t doc);


  /**  Imports a #SYSTEMUTIL_XML_Node_t from another #SYSTEMUTIL_XML_Document_t
   *  into this #SYSTEMUTIL_XML_Document_t.  
   *  The new #SYSTEMUTIL_XML_Node_t does not a have parent node: it is a clone of 
   *  the original #SYSTEMUTIL_XML_Node_t with the #ownerDocument set to #doc.  
   *  The #deep parameter controls whether all the children of the 
   *  #SYSTEMUTIL_XML_Node_t are imported.  
   *
   *  @param[in] doc The #SYSTEMUTIL_XML_Document_t into which to import.
   *  @param[in] importNode The #SYSTEMUTIL_XML_Node_t to import.
   *  @param[in] deep #TRUE to import all children of #importSYSTEMUTIL_XML_Node_t or #FALSE
   *             to import only the root node.
   *  @param[out] rtNode A pointer to a new #SYSTEMUTIL_XML_Node_t owned by #doc.
   *
   *  @return [#SYSTEMUTIL_STATUS_OK] The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] Either #doc or
   *            #importSYSTEMUTIL_XML_Node_t is not a valid pointer.
   *  @return [#SYSTEMUTIL_STATUS_NOT_SUPPORTED] #importSYSTEMUTIL_XML_Node_t is a
   *            #SYSTEMUTIL_XML_Document_t, which cannot be imported.
   *  @return [#SYSTEMUTIL_STATUS_FAILED] The import operation failed because the
   *            #SYSTEMUTIL_XML_Node_t to be imported could not be cloned.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Document_importNode(SYSTEMUTIL_XML_Document_t doc,     
                                   SYSTEMUTIL_XML_Node_t importNode,
                                   bool deep,
                                   SYSTEMUTIL_XML_Node_t *rtNode);
/*@}*/


/*================================================================
*   Element interfaces
*=================================================================*/

/**@name Interface ELEMENT
 * The #SYSTEMUTIL_XML_Element_t interface represents an element in an XML document.
 * Only #SYSTEMUTIL_XML_Element_ts are allowed to have attributes, which are stored in the
 * #attributes member of a #SYSTEMUTIL_XML_Node_t.  The #SYSTEMUTIL_XML_Element_t interface
 * extends the #SYSTEMUTIL_XML_Node_t interface and adds more operations to manipulate
 * attributes.
 */
/*@{*/

  /**  Initializes a #SYSTEMUTIL_XML_SYSTEMUTIL_XML_Element_t node.
   *
   *  @param[in] element The #SYSTEMUTIL_XML_Element_t to initialize.
   *
   *  @return [void] This function does not return a value.
   */

void
SYSTEMUTIL_XML_Element_init(SYSTEMUTIL_XML_Element_t element);


  /**  Returns the name of the tag as a constant string for the given Element.
   *
   *  @param[in] element The #SYSTEMUTIL_XML_Element_t from which to retrieve the name.
   *
   *  @return [#DOMString]  A #DOMString representing the name of the
   *                            #SYSTEMUTIL_XML_Element_t.
   *  @return [#DOMString: NULL]  The #element is an NULL pointer.
   */

const DOMString
SYSTEMUTIL_XML_Element_getTagName(SYSTEMUTIL_XML_Element_t element);


  /**  Retrieves an attribute of an #SYSTEMUTIL_XML_Element_t by name.
   *
   *  @param[in] element The #SYSTEMUTIL_XML_Element_t from which to retrieve the attribute.
   *  @param[in] name The name of the attribute to retrieve.
   *
   *  @return [#DOMString] A #DOMString representing the value of the attribute.
   *  @return [#DOMString: NULL] Either #element or #name have an #NULL value.
   */

const DOMString
SYSTEMUTIL_XML_Element_getAttribute(SYSTEMUTIL_XML_Element_t element,  
                                    const DOMString name);

                                    
  /**  Adds a new attribute to an #SYSTEMUTIL_XML_Element_t.  
   *  If an attribute with the same name already exists, the attribute value 
   *  will be updated with the new value in #value.
   *
   *  @param[in] element The #SYSTEMUTIL_XML_Element_t on which to set the attribute.
   *  @param[in] name The name of the attribute.
   *  @param[in] value The value of the attribute.  Note that this is
   *                a non-parsed string and any markup must be escaped.
   *
   *  @return [#SYSTEMUTIL_STATUS_OK] The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] Either #element,
   *            #name, or #value is #NULL.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] #name contains an
   *            illegal character.
   *  @return [#SYSTEMUTIL_STATUS_NO_MEMORY] Not enough free memory exists
   *            to complete the operation.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Element_setAttribute(SYSTEMUTIL_XML_Element_t element,  
                                    const DOMString name,
                                    const DOMString value);

                                    
  /**  Removes an attribute by name.
   *
   *  @param[in] element The #SYSTEMUTIL_XML_Element_t from which to remove the attribute.
   *  @param[in] name The name of the attribute to remove.
   *
   *  @return [#SYSTEMUTIL_STATUS_OK] The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] Either #element or
   *            #name is #NULL.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Element_removeAttribute(SYSTEMUTIL_XML_Element_t element,  
                                       const DOMString name);

                                       
  /**  Retrieves an attribute node by name. See 
   *  #SYSTEMUTIL_XML_Element_getAttributeNodeNS to retrieve an attribute node using
   *  a qualified name or namespace URI.
   *
   *  @param[in] element The #SYSTEMUTIL_XML_Element_t from which to get the attribute node.
   *  @param[in] name The name of the attribute node to find.
   *
   *  @return [#SYSTEMUTIL_XML_Attr_t] A pointer to the attribute matching #name 
   *  @return [#SYSTEMUTIL_XML_ATTR_ILLEGAL_VALUE] Either #element or #name is NULL pointer.
   */

SYSTEMUTIL_XML_Attr_t
SYSTEMUTIL_XML_Element_getAttributeNode(SYSTEMUTIL_XML_Element_t element,  
                                        const DOMString name);

                                        
  /**  Adds a new attribute node to an #SYSTEMUTIL_XML_Element_t.  
   *  If an attribute already exists with #newAttr as a name, it will 
   *  be replaced with the new one and the old one will be returned in #rtAttr.
   *
   *  @param[in] element The #SYSTEMUTIL_XML_Element_t in which to add the new attribute.
   *  @param[in] newAttr The new #SYSTEMUTIL_XML_Attr_t to add.
   *  @param[out] rtAttr A pointer to an #SYSTEMUTIL_XML_Attr_t where the old
   *               #SYSTEMUTIL_XML_Attr_t will be stored.  This will have
   *               a #NULL if no prior node existed.
   *
   *  @return [#SYSTEMUTIL_STATUS_OK] The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] Either #element or
   *            #newAttr is #NULL.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_OBJECT] #newAttr does not belong
   *            to the same one as #element.
   *  @return [#SYSTEMUTIL_STATUS_IN_USE] #newAttr is already
   *            an attribute of another #SYSTEMUTIL_XML_Element_t.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Element_setAttributeNode(SYSTEMUTIL_XML_Element_t element,  
                                        SYSTEMUTIL_XML_Attr_t newAttr,
                                        SYSTEMUTIL_XML_Attr_t *rtAttr );

                                        
  /**  Removes the specified attribute node from an #SYSTEMUTIL_XML_Element_t.
   *
   *  @param[in] element The #SYSTEMUTIL_XML_Element_t from which to remove the attribute.
   *  @param[in] oldAttr The attribute to remove from the #SYSTEMUTIL_XML_Element_t.
   *  @param[out] rtAttr A pointer to an attribute in which to place the removed attribute.
   *
   *  @return [#SYSTEMUTIL_STATUS_OK] The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] Either #element or
   *            #oldAttr is #NULL.
   *  @return [#SYSTEMUTIL_STATUS_NOT_FOUND] #oldAttr is not among the list
   *            attributes of #element.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Element_removeAttributeNode(SYSTEMUTIL_XML_Element_t element,  
                                           SYSTEMUTIL_XML_Attr_t oldAttr,
                                           SYSTEMUTIL_XML_Attr_t *rtAttr);

  /**  Returns a #SYSTEMUTIL_XML_NodeList_t of all #Elements with
   *  a given tag name, in the order in which they are encountered in a
   *  pre-order traversal of this #SYSTEMUTIL_XML_Element_t tree.
   *
   *  @param[in] element The #SYSTEMUTIL_XML_Element_t from which to start the search.
   *  @param[in] tagName The name of the tag for which to search.
   *
   *  @return [#SYSTEMUTIL_XML_NodeList_t] A #SYSTEMUTIL_XML_NodeList_t of the matching 
   *            #SYSTEMUTIL_XML_Element_ts.
   *  @return [#SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE] The #element is a NULL pointer.
   */

SYSTEMUTIL_XML_NodeList_t
SYSTEMUTIL_XML_Element_getElementsByTagName(SYSTEMUTIL_XML_Element_t element,
                                            const DOMString tagName);

                                            
/* introduced in DOM 2 */
  /**  Retrieves an attribute value using the local name and namespace URI.
   *
   * @param[in] element The #SYSTEMUTIL_XML_Element_t from which to get the attribute value.
   * @param[in] namespaceURI The namespace URI of the attribute.
   * @param[in] localname The local name of the attribute.
   *
   *  @return [#DOMString] A #DOMString representing the value of the matching attribute.
   *  @return [#DOMString: NULL] Either #element, #namespaceURI, #localname is a NULL pointer.
   */

const DOMString
SYSTEMUTIL_XML_Element_getAttributeNS(SYSTEMUTIL_XML_Element_t element,       
                                      const DOMString namespaceURI,
                                      const DOMString localname);

                                      
  /**  Adds a new attribute to an #SYSTEMUTIL_XML_Element_t using the 
   *  local name and namespace URI. If another attribute matches the same local name 
   *  and namespace, the prefix is changed to be the prefix part of the 
   *  #qualifiedName and the value is changed to #value.
   *
   *  @param[in] element The #SYSTEMUTIL_XML_Element_t on which to set the attribute.
   *  @param[in] namespaceURI The namespace URI of the new attribute.
   *  @param[in] qualifiedName The qualified name of the attribute.
   *  @param[in] value The new value for the attribute.
   *
   *  @return [#SYSTEMUTIL_STATUS_OK]  The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER]  Either #element,
   *            #namespaceURI, #qualifiedName, or #value is
   *            #NULL.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER]  #qualifiedName contains
   *            an invalid character.
   *  @return [#SYSTEMUTIL_STATUS_NAMESPACE_ERR]  Either the #qualifiedName or
   *            #namespaceURI is malformed. 
   *  @return [#SYSTEMUTIL_STATUS_NO_MEMORY]  Not enough free memory exist
   *            to complete the operation.
   *  @return [#SYSTEMUTIL_STATUS_FAILED] The operation could not be completed.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Element_setAttributeNS(SYSTEMUTIL_XML_Element_t element,
                                      const DOMString namespaceURI,
                                      const DOMString qualifiedName,
                                      const DOMString value );

                                      
  /**  Removes an attribute using the namespace URI and local name.
   *
   *  @param[in] element The #SYSTEMUTIL_XML_Element_t from which to remove the attribute.
   *  @param[in] namespaceURI The namespace URI of the attribute.
   *  @param[in] localName The local name of the attribute.
   *
   *  @return [#SYSTEMUTIL_STATUS_OK] The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] Either #element,
   *            #namespaceURI, or #localName is #NULL.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Element_removeAttributeNS(SYSTEMUTIL_XML_Element_t element,        
                                         const DOMString namespaceURI,
                                         const DOMString localName );

                                         
  /**  Retrieves an #SYSTEMUTIL_XML_Attr_t node by local name and namespace URI.
   *
   *  @param[in] element The #SYSTEMUTIL_XML_Element_t from which to get the attribute.
   *  @param[in] namespaceURI The namespace URI of the attribute.
   *  @param[in] localName The local name of the attribute.
   *
   *  @return [#SYSTEMUTIL_XML_Attr_t] A pointer to an #SYSTEMUTIL_XML_Attr_t 
   *  @return [#SYSTEMUTIL_XML_ATTR_ILLEGAL_VALUE] on an error.
   */

SYSTEMUTIL_XML_Attr_t
SYSTEMUTIL_XML_Element_getAttributeNodeNS(SYSTEMUTIL_XML_Element_t element,        
                                          const DOMString namespaceURI,
                                          const DOMString localName);

                                          
  /**  Adds a new attribute node.  If an attribute with the same local name
   *  and namespace URI already exists in the #SYSTEMUTIL_XML_Element_t, the existing
   *  attribute node is replaced with #newAttr and the old returned in
   *  #rcAttr.
   *
   *  @param[in] element The #SYSTEMUTIL_XML_Element_t in which to add the attribute node.
   *  @param[in] newAttr The new #SYSTEMUTIL_XML_Attr_t to add.
   *  @param[out] rcAttr A pointer to the replaced #SYSTEMUTIL_XML_Attr_t, if it exists.
   *
   *  @return [#SYSTEMUTIL_STATUS_OK] The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] Either #element or
   *            #newAttr is #NULL.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_OBJECT] #newAttr does not belong
   *            to the same document as #element.
   *  @return [#SYSTEMUTIL_STATUS_IN_USE] #newAttr already is an
   *            attribute of another #SYSTEMUTIL_XML_Element_t.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Element_setAttributeNodeNS(SYSTEMUTIL_XML_Element_t element,  
                                          SYSTEMUTIL_XML_Attr_t   newAttr,
                                          SYSTEMUTIL_XML_Attr_t *rcAttr );

                                          
  /**  Returns a #SYSTEMUTIL_XML_NodeList_t of all #Elements with a
   *  given tag name, in the order in which they are encountered in the
   *  pre-order traversal of the #SYSTEMUTIL_XML_Element_t tree.
   *
   *  @param[in] element The #SYSTEMUTIL_XML_Element_t from which to start the search.
   *  @param[in] namespaceURI The namespace URI of the #SYSTEMUTIL_XML_Element_ts to find.
   *  @param[in] localName The local name of the #SYSTEMUTIL_XML_Element_ts to find.
   *
   *  @return [#SYSTEMUTIL_XML_NodeList_t] A #SYSTEMUTIL_XML_NodeList_t of matching #SYSTEMUTIL_XML_Element_ts 
   *  @return [#SYSTEMUTIL_XML_NodeList_t: #SYSTEMUTIL_XML_NODELIST_ILLEGAL_VALUE] on an error.
   */

SYSTEMUTIL_XML_NodeList_t
SYSTEMUTIL_XML_Element_getElementsByTagNameNS(SYSTEMUTIL_XML_Element_t element,
                                              const DOMString namespaceURI,
                                              const DOMString localName);

                                              
  /**  Queries whether the #SYSTEMUTIL_XML_Element_t has an attribute with 
   *  the given name or a default value.
   *
   *  @param[in] element The #SYSTEMUTIL_XML_Element_t on which to check for an attribute.
   *  @param[in] name The name of the attribute for which to check.
   *  @param[out] has_attribute [BOOL] #TRUE if the #SYSTEMUTIL_XML_Element_t has an
   *  attribute with this name or has a default value for that attribute, otherwise #FALSE.
   *
   *  @return [#SYSTEMUTIL_STATUS_OK] The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] The #element or #name pointers are NULL.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Element_hasAttribute(SYSTEMUTIL_XML_Element_t element,
                                    const DOMString name,
                                    bool * has_attribute);

                                    
  /**  Queries whether the #SYSTEMUTIL_XML_Element_t has an attribute with the given
   *  local name and namespace URI or has a default value for that attribute.
   *
   *  @param[in] element The #SYSTEMUTIL_XML_Element_t on which to check for the attribute.
   *  @param[in] namespaceURI The namespace URI of the attribute.
   *  @param[in] localName The local name of the attribute.
   *  @param[out] has_attributeNS [BOOL] #TRUE if the #SYSTEMUTIL_XML_Element_t has an 
   *            attribute with the given namespace and local name or has a default 
   *            value for that attribute, otherwise #FALSE.
   *
   *  @return [#SYSTEMUTIL_STATUS_OK] The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] The #element or #namespaceURI 
   *            or #localName have NULL pointer.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_Element_hasAttributeNS(SYSTEMUTIL_XML_Element_t element,       
                                      const DOMString namespaceURI,
                                      const DOMString localName,
                                      bool * has_attributeNS);

                                      
  /**  Frees the given #SYSTEMUTIL_XML_Element_t and any subtree of the 
   *            #SYSTEMUTIL_XML_Element_t.
   *
   *  @param[in] element The #SYSTEMUTIL_XML_Element_t to free.
   *
   *  @return [void] This function does not return a value.
   */

void
SYSTEMUTIL_XML_Element_free(SYSTEMUTIL_XML_Element_t element);

/*@}*/


/*================================================================
*   NamedNodeMap interfaces
*=================================================================*/

/**@name Interface NAMEDNODEMAP
 * A #SYSTEMUTIL_XML_NamedNodeMap_t object represents a list of objects that can be
 * accessed by name.  A #SYSTEMUTIL_XML_NamedNodeMap_t maintains the objects in
 * no particular order.  The #SYSTEMUTIL_XML_Node_t interface uses a NAMEDNODEMAP
 * to maintain the attributes of a node.
 */
/*@{*/

  /**  Returns the number of items contained in this #SYSTEMUTIL_XML_NamedNodeMap_t.
   *
   *  @param[in] nnMap The #SYSTEMUTIL_XML_NamedNodeMap_t from which to retrieve the size.
   *
   *  @return [uint32_t]  The number of nodes in this map.
   */

uint32_t
SYSTEMUTIL_XML_NamedNodeMap_getLength(SYSTEMUTIL_XML_NamedNodeMap_t nnMap);


  /**  Retrieves a #SYSTEMUTIL_XML_Node_t from the #SYSTEMUTIL_XML_NamedNodeMap_t by name.
   * 
   *  @param[in] nnMap The #SYSTEMUTIL_XML_NamedNodeMap_t to search.
   *  @param[in] name The name of the #SYSTEMUTIL_XML_Node_t to find.
   *
   *  @return [#SYSTEMUTIL_XML_Node_t]  A #SYSTEMUTIL_XML_Node_t node item of given name. 
   *  @return [#SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE] on an error
   */

SYSTEMUTIL_XML_Node_t
SYSTEMUTIL_XML_NamedNodeMap_getNamedItem(SYSTEMUTIL_XML_NamedNodeMap_t nnMap,
                                         const DOMString name);

                                                                                  
  /**  Retrieves a #SYSTEMUTIL_XML_Node_t from a #SYSTEMUTIL_XML_NamedNodeMap_t specified by a
   *  numerical index.
   *
   *  @param[in] nnMap The #SYSTEMUTIL_XML_NamedNodeMap_t from which to remove the
   *         #SYSTEMUTIL_XML_Node_t.
   *  @param[in] idx The index into the map to remove.
   *
   *  @return [#SYSTEMUTIL_XML_Node_t] A pointer to the #SYSTEMUTIL_XML_Node_t on found.
   *  @return [#SYSTEMUTIL_XML_Node_t: NULL] If given a incorrect index value.
   */

SYSTEMUTIL_XML_Node_t
SYSTEMUTIL_XML_NamedNodeMap_item(SYSTEMUTIL_XML_NamedNodeMap_t nnMap,
                                 uint32_t idx);

                                 
  /**  Frees a #SYSTEMUTIL_XML_NamedNodeMap_t. The #SYSTEMUTIL_XML_Node_ts 
   *  inside the map are not freed, just the #SYSTEMUTIL_XML_NamedNodeMap_t object.
   *
   *  @param[in] nnMap The #NamedNodeMap to free.
   *
   *  @return [void] This function does not return a value.
   */

void
SYSTEMUTIL_XML_NamedNodeMap_free(SYSTEMUTIL_XML_NamedNodeMap_t nnMap);

/*@}*/


/*================================================================
*   NodeList interfaces
*=================================================================*/

/**@name Interface NODELIST
 * The #SYSTEMUTIL_XML_NodeList_t interface abstracts an ordered collection of
 * nodes.  Note that changes to the underlying nodes will change
 * the nodes contained in a #SYSTEMUTIL_XML_NodeList_t.  
 */
/*@{*/

  /**  Retrieves a #SYSTEMUTIL_XML_Node_t from a #SYSTEMUTIL_XML_NodeList_t
   *  specified by a  numerical index.
   *
   *  @param[in] nList The #SYSTEMUTIL_XML_NodeList_t from which to retrieve the #SYSTEMUTIL_XML_Node_t.
   *  @param[in] idx The index into the #SYSTEMUTIL_XML_NodeList_t to retrieve.
   *
   *  @return [#SYSTEMUTIL_XML_Node_t] A pointer to a #SYSTEMUTIL_XML_Node_t 
   *  @return [#SYSTEMUTIL_XML_NODE_ILLEGAL_VALUE] If the index is greater
   *           than or equal to the number of nodes in the list i.e. on an error.
   */

SYSTEMUTIL_XML_Node_t
SYSTEMUTIL_XML_NodeList_item(SYSTEMUTIL_XML_NodeList_t nList,
                             uint32_t idx );

                             
  /**  Returns the number of #Nodes in a #SYSTEMUTIL_XML_NodeList_t.
   *
   *  @param[in] nList The #SYSTEMUTIL_XML_NodeList_t for which to retrieve the number of #Nodes.
   *
   *  @return [uint32_t] The number of #Nodes in the #SYSTEMUTIL_XML_NodeList_t.
   */

uint32_t
SYSTEMUTIL_XML_NodeList_length(SYSTEMUTIL_XML_NodeList_t nList);


  /**  Frees a #SYSTEMUTIL_XML_NodeList_t object.  Since the underlying 
   *  #Nodes are references, they are not freed using this operating.  
   *  This only frees the #SYSTEMUTIL_XML_NodeList_t object.
   *
   *  @param[in] nList The #SYSTEMUTIL_XML_NodeList_t to free.
   *
   *  @return [void] This function does not return a value.
   */

void
SYSTEMUTIL_XML_NodeList_free(SYSTEMUTIL_XML_NodeList_t nList);

/*@} Interface NodeList*/



/**@name SYSTEMUTIL_XML API
 * The SYSTEMUTIL_XML API contains utility functions that are not part of the 
 * standard DOM interfaces.They include functions to create a DOM structure 
 * from a file or buffer, create an XML file from a DOM structure, and 
 * manipulate DOMString objects.
 */

/*================================================================
 *   SYSTEMUTIL_XML interfaces
 *================================================================*/

  /**  Renders a #SYSTEMUTIL_XML_Node_t and all sub-elements into an XML document
   *  representation.  The caller is required to free the #DOMString returned from 
   *  this function using #SYSTEMUTIL_XML_FreeDOMString when it is no longer required.
   *
   *  Note that this function can be used for any #SYSTEMUTIL_XML_Node_t-derived
   *  interface.  The difference between #SYSTEMUTIL_XML_PrintDocument and
   *  #SYSTEMUTIL_XML_PrintSYSTEMUTIL_XML_Node_t is #SYSTEMUTIL_XML_PrintDocument 
   *  includes the XML prolog. While #SYSTEMUTIL_XML_PrintSYSTEMUTIL_XML_Node_t 
   *  only produces XML elements. 
   *  An XML document is not well formed unless it includes the prolog and at least one element.
   *
   *  This function  introduces lots of white space to print the #DOMString in readable  format.
   *
   *  @param[in] doc
   *
   *  @return [#DOMString] A #DOMString with the XML document representation of the DOM tree 
   *  @return [#DOMString: NULL] The #doc is a NULL pointer.
   */

DOMString
SYSTEMUTIL_XML_PrintDocument(SYSTEMUTIL_XML_Document_t doc);


  /**  Renders a #SYSTEMUTIL_XML_Node_t and all sub-elements into an XML text
   *  representation.  The caller is required to free the #DOMString
   *  returned from this function using #SYSTEMUTIL_XML_FreeDOMString when it
   *  is no longer required.
   *
   *  @param[in] doc The root of the #SYSTEMUTIL_XML_Node_t tree to render to XML text.
   *
   *  Note that this function can be used for any #SYSTEMUTIL_XML_Node_t-derived
   *  interface.  A similar #SYSTEMUTIL_XML_PrintDocument function is defined
   *  to avoid casting when printing whole documents. This function introduces 
   *  lots of white space to print the #DOMString in readable format.
   *
   *  @return [#DOMString] A #DOMString with the XML text representation of the DOM tree 
   *  @return [#DOMString: NULL] The #doc is a NULL pointer.
   */

DOMString
SYSTEMUTIL_XML_PrintNode(SYSTEMUTIL_XML_Node_t doc);


  /**  Renders a #SYSTEMUTIL_XML_Node_t and all sub-elements into an XML document
   *  representation.  The caller is required to free the #DOMString
   *  returned from this function using #SYSTEMUTIL_XML_FreeDOMString when it
   *  is no longer required.
   *
   *  Note that this function can be used for any #SYSTEMUTIL_XML_Node_t-derived
   *  interface.  The difference between #SYSTEMUTIL_XML_DocumenttoString and
   *  #SYSTEMUTIL_XML_NodetoString is #SYSTEMUTIL_XML_DocumenttoString includes the XML
   *  prolog while #SYSTEMUTIL_XML_NodetoString only produces XML elements. An XML
   *  document is not well formed unless it includes the prolog
   *  and at least one element.
   *
   *  @param[in] doc The root of the #SYSTEMUTIL_XML_Node_t tree to render to XML text.
   *  @param[in] ctx The client context created by calling SYSTEMUTIL_CTX_ContextCreate()
   *
   *  @return [#DOMString] A #DOMString with the XML text representation of the DOM tree 
   *  @return [#DOMString: #NULL] Either #doc is a NULL pointer or the #ctx is not a valid 
   *                Systemutil CTX. 
   */

DOMString
SYSTEMUTIL_XML_DocumenttoString(SYSTEMUTIL_XML_Document_t doc,
                                SYSTEMUTIL_CTX_Context ctx);
                                
                                
  /**  Renders a #SYSTEMUTIL_XML_Node_t and all sub-elements into a string XML document
   *  representation, using the buffer provided as destination.
   *
   *  The function will only write up to the maximum size specified to the buffer,
   *  returning an error if the XML document is larger. Apart from the destination buffer, 
   *  this function behaves like #SYSTEMUTIL_XML_DocumenttoString.
   *
   *  @param[in] doc The root of the #SYSTEMUTIL_XML_Document_t tree to render to XML text.
   *  @param[in] buffer Buffer to use for the detination string.
   *  @param[in] buffer_size Maximum number of bytes to write
   *
   *  @return [#SYSTEMUTIL_STATUS_OK]  The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_FAILED]  The XML document is too big for the buffer provided.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_DocumenttoStringInBuffer(SYSTEMUTIL_XML_Document_t doc,
                                        char* buffer, uint32_t buffer_size);

                                        
  /**  Renders a #SYSTEMUTIL_XML_Node_t and all sub-elements into an XML text
   *  representation.  The caller is required to free the #DOMString
   *  returned from this function using #SYSTEMUTIL_XML_FreeDOMString when it
   *  is no longer required.
   *
   *  Note that this function can be used for any #SYSTEMUTIL_XML_Node_t-derived
   *  interface.  The difference between #SYSTEMUTIL_XML_NodetoString and
   *  #SYSTEMUTIL_XML_DocumenttoString is #SYSTEMUTIL_XML_NodetoString does not include
   *  the XML prolog, it only produces XML elements.
   *
   *  @param[in] doc The root of the #SYSTEMUTIL_XML_Node_t tree to render to XML text.
   *  @param[in] ctx The client context created by calling SYSTEMUTIL_CTX_ContextCreate()
   *
   *  @return [#DOMString]  A #DOMString with the XML text representation of the DOM tree 
   *  @return [#DOMString: NULL]  Either #doc is a NULL pointer or the #ctx is not a valid 
   *                Systemutil CTX. 
   */

DOMString
SYSTEMUTIL_XML_NodetoString(SYSTEMUTIL_XML_Node_t doc,
                            SYSTEMUTIL_CTX_Context ctx);

                            
  /**  Renders a #SYSTEMUTIL_XML_Node_t and all sub-elements into a string XML
   *  representation, using the buffer provided as destination.
   *
   *  The function will only write up to the maximum size specified to the buffer,
   *  returning an error if the XML text is larger. Apart from the destination buffer, 
   *  this function behaves like #SYSTEMUTIL_XML_NodetoString.
   *
   *  @param[in] doc The root of the #SYSTEMUTIL_XML_Node_t tree to render to XML text.
   *  @param[in] buffer Buffer to use for the detination string.
   *  @param[in] buffer_size Maximum number of bytes to write
   *
   *  @return [#SYSTEMUTIL_STATUS_OK] The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_FAILED] The XML document is too big for
   *            the buffer provided.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_NodetoStringInBuffer(SYSTEMUTIL_XML_Node_t doc,
                                    char* buffer, uint32_t buffer_size);


  /**  Parses an XML text buffer converting it into an SYSTEMUTIL_XML DOM representation.
   *  The #SYSTEMUTIL_XML_ParseBuffer API returns an error code representing the actual failure
   *  rather than just #NULL.
   *
   *  @param[in] buffer The buffer that contains the XML text to convert to a
   *            #SYSTEMUTIL_XML_Document_t.
   *
   *  @param[in] doc A point to store the #SYSTEMUTIL_XML_Document_t if file correctly
   *          parses or #NULL on an error.
   *  @param[in] ctx The client context created by calling SYSTEMUTIL_CTX_ContextCreate()
   *
   *  @return [#SYSTEMUTIL_STATUS_OK]  The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER]  The #buffer is not a valid
   *            pointer or #doc is a empty pointer address.
   *  @return [#SYSTEMUTIL_STATUS_NO_MEMORY]  Not enough free memory exists
   *            to complete this operation.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_OBJECT] The given #ctx is not a valid Systemutil CTX.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_ParseBuffer(const uint8_t *buffer,
                           SYSTEMUTIL_XML_Document_t *doc,
                           SYSTEMUTIL_CTX_Context ctx);

                           
  /**  Parses an XML text file converting it into an SYSTEMUTIL_XML DOM representation.
   *  The #SYSTEMUTIL_XML_LoadDocument API returns a an error code representing the actual failure
   *  rather than just #NULL.
   *
   *  @param[in] xmlFile The filename of the XML text to convert to a #SYSTEMUTIL_XML_Document_t.
   *  @param[out] doc A pointer to the #SYSTEMUTIL_XML_Document_t if file correctly parses
   *               or #NULL on an error.
   *  @param[in] ctx The client context created by calling SYSTEMUTIL_CTX_ContextCreate().
   *
   *  @return [#SYSTEMUTIL_STATUS_OK] The operation completed successfully.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_PARAMETER] The #xmlFile is not a valid pointer.
   *  @return [#SYSTEMUTIL_STATUS_NO_MEMORY] Not enough free memory exists
   *            to complete this operation.
   *  @return [#SYSTEMUTIL_STATUS_INVALID_OBJECT] The given #ctx is not a valid Systemutil CTX.
   */

SYSTEM_STATUS
SYSTEMUTIL_XML_LoadDocument(const uint8_t* xmlFile,
                            SYSTEMUTIL_XML_Document_t *doc,
                            SYSTEMUTIL_CTX_Context ctx);

                            
  /**  Clones an existing #DOMString.
   *
   *  @param[in] src The source #DOMString to clone.
   *  @param[in] ctx The systemutil context value of caller
   *
   *  @return [#DOMString] A new #DOMString that is a duplicate of the
   *                      original or #NULL if the operation could not
   *                      be completed.
   */

DOMString
SYSTEMUTIL_XML_CloneDOMString(const DOMString src, SYSTEMUTIL_CTX_Context ctx);


  /**  Frees a #DOMString.
   *
   *  @param[in] buf The #DOMString to free.
   *  @param[in] ctx The client context created by calling SYSTEMUTIL_CTX_ContextCreate().
   *
   *  @return [void] This function does not return a value.
   */

void 
SYSTEMUTIL_XML_FreeDOMString(DOMString buf, SYSTEMUTIL_CTX_Context ctx);

/** 
   * \}
   */

/** 
  * \}
   */

#ifdef __cplusplus
}
#endif
#endif /*_SYSTEMUTIL_XML_H_*/
