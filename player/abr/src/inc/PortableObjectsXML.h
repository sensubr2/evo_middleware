/*
 * Copyright (c) 2012: NDS Limited 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#ifndef PORTABLEOBJECTSXML_H
#define PORTABLEOBJECTSXML_H

#include "AbrCommon.h"
#include "PortableObjects.h"

namespace abr {

namespace porting {

/**
 * Convert an xsd Duration type PnYnMnDTnHnMnS into an integer 
 * @param duration The xsd duration string
 * @param timescale The timescale to use (ie 1000 = ms)
 * @return The duration expressed in timescale units
 */
uint64_t xsdDurationTouint64_t(const string &duration, const uint64_t &timescale);

/**
 * Convert an xsd Duration type PnYnMnDTnHnMnS into an integer 
 * @param duration The duration in timescale units (ie 1000 = ms)
 * @param timescale The timescale to use 
 * @return The xsd duration string
 */
porting::string uint64ToXsdDuration(porting::uint64_t duration, const porting::uint64_t &timescale);

/*******************************************************************************

To use a different xml parser than pugixml:

Add appropriate source and header files to implement the functionality of:
        XMLAttributeImpl 
        XMLNodeImpl
        XMLDocumentImpl

The interface for these 3 classes is defined below. The pugixml implementation is in:
        PortableObjectsXMLImplPugi.h
        PortableObjectsXMLImplPugi.cpp
        

EMPTY DOCUMENTS, ELEMENTS AND NODES
-----------------------------------

When first constructed, XMLDocument, XMLNode & XMLAttribute are considered
to be empty. That is, the following methods should behave this way:

    XMLDocument::empty()            should return true

    XMLNode::empty()                should return true
    XMLNode::getChildValue()        should return an empty string

    XMLAttribute::valueAsString()   should return an empty string
    XMLAttribute::valueAsUint()     should return 0
    XMLAttribute::valueAsInt()      should return 0
    XMLAttribute::valueAsDouble()   should return 0

If any of the find methods fail to locate an attribute or node, they
should return empty objects that behave as above

*******************************************************************************/


// Forward declarations
class XMLAttributeImpl;
class XMLNodeImpl;
class XMLDocumentImpl;

/// Select namespace comparision logic for case-sensitivity, Namespace names should be case-sensitive, but sometimes bad documents are created
enum XMLNsLookup {
    XmlNsCaseSensitive,
    XmlNsCaseInsensitive
};
    
/**
 * XML attribute wrapper
 */
class XMLAttribute {

public:

    /**
     * Default constructor
     */
    XMLAttribute();
    
    /**
     * Constructor from an underlying xml attribute
     * @param xmlAttributeImpl The attribute
     */
    XMLAttribute(const XMLAttributeImpl &xmlAttributeImpl);
    
    /**
     * Copy constructor
     * @param xmlAttribute The attribute to copy
     */
    XMLAttribute(const XMLAttribute &xmlAttribute);
    
    /**
     * Destructor
     */
    ~XMLAttribute();

    /**
     * Assignment operator to setup from an underlying xml attribute
     * @param xmlAttributeImpl The attribute
     * @return self
     */
    XMLAttribute &operator=(const XMLAttributeImpl &xmlAttributeImpl);

    /**
     * Assignment operator to setup from an existing attrbute
     * @param xmlAttribute The attribute
     * @return self
     */
    XMLAttribute &operator=(const XMLAttribute &xmlAttribute);
    
    /**
     * Access the underlying pointer
     * @return A pointer to the underlying object
     */
    const auto_ptr<XMLAttributeImpl> &getXMLAttributeImpl() const;
    
    /**
     * Return the value of this attribute as a string
     * @return The value of this attribute
     */
    porting::string valueAsString() const;

    /**
     * Return the value of this attribute as an unsigned int
     * @return The value of this attribute
     */
    unsigned int valueAsUint() const;

    /**
     * Return the value of this attribute as an int
     * @return The value of this attribute
     */
    int valueAsInt() const;

    /**
     * Return the value of this attribute as an boolean
     * @return The value of this attribute
     */
    bool valueAsBool() const;

    /**
     * Return the value of this attribute as a double
     * @return The value of this attribute
     */
    double valueAsDouble() const;

    
    /**
     * Set the value at this attribute with various overrides
     * @param value The value of the attribute to be set
     * @return A success flag
     */
    bool setValue(const porting::string &value);
    bool setValue(const bool value);
    bool setValue(const porting::uint64_t value);
    bool setValue(const porting::int64_t value);
    bool setValue(const porting::uint32_t value);
    bool setValue(const porting::int32_t value);

    /**
     * Determine if this is an empty attribute
     * @return A flag indicating whether this attribute is empty
     */
    bool empty() const;

private:

    /// Internal xml attribute instance
    auto_ptr<XMLAttributeImpl> m_xmlAttributeImpl;
};

/**
 * XML node wrapper
 */
class XMLNode {

public:

    /**
     * Default constructor
     */
    XMLNode();
    
    /**
     * Construct from an underlying xml node
     * @param xmlNodeImpl The node
     */
    XMLNode(const XMLNodeImpl &xmlNodeImpl);

    /**
     * Copy constructor
     * @param xmlNode The node to copy
     */
    XMLNode(const XMLNode &xmlNode);
    
    /**
     * Destructor
     */
   ~XMLNode();
   
   /**
     * Assignment operator to setup from an underlying xml node
     * @param xmlNodeImpl The node
     * @return self
     */
    XMLNode &operator=(const XMLNodeImpl &xmlNodeImpl);

    /**
     * Assignment operator to setup from an existing node
     * @param xmlNode The node
     * @return self
     */
    XMLNode &operator=(const XMLNode &xmlNode);
    
    /**
     * Access the underlying pointer
     * @return A pointer to the underlying object
     */
    const auto_ptr<XMLNodeImpl> &getXMLNodeImpl() const;
    
    /**
     * Append an attribute to this node
     * @param attrName The name of the attribute to append
     * @return The created child attribute
     */
    XMLAttribute appendAttribute(const porting::string &attrName);

    /**
     * Append a child node to this node
     * @param nodeName The name of the child node to append
     * @return The created child node
     */
    XMLNode appendChild(const porting::string &nodeName);

    /**
     * Append a copy of a given node to this node
     * @param node The node to copy
     * @return deepCopy A flag indicating to make a deep copy
     *          false: only the node attributes and node value are copied
     *          true:  the a full copy of the tree is made
     */
    XMLNode appendChild(const XMLNode &node, const bool deepCopy);

    /**
     * Determine if this is an empty node
     * @return A flag indicating whether this node is empty
     */
    bool empty() const;

    /**
     * Return the XML subtree as a string
     * @return The xml Node as a string
     */
    porting::string getContentAsString()const;

    /**
     * Find and return a child node of this node
     * @param nodeName The localname of the node in question
     * @param nodeNamespace The namespace that the node name should be interpreted with
     * @param nsLookupMode Namespace names should be case-sensitive, but sometimes bad documents are created, disable the case-sensitivity (ns should be lower-case)
     * @return The node in question (or an empty node)
     */
    XMLNode findChild(const porting::string &nodeName, const porting::string &nodeNamespace, const XMLNsLookup nsLookupMode = XmlNsCaseSensitive) const;
    /**
     * Find and return a child node of this node
     * @param nodeName The name of the node in question
     * @return The node in question (or an empty node)
     */
    XMLNode findChildIgnoringNamespace(const porting::string &nodeName) const;

    /**
     * Find and return a child attribute of this node
     * @param nodeName The localname of the attribute in question
     * @param nodeNamespace The namespace that the node name should be interpreted with
     * @param nsLookupMode Namespace names should be case-sensitive, but sometimes bad documents are created, disable the case-sensitivity (ns should be lower-case)
     * @return The attribute in question (or an empty attribute)
     */
    XMLAttribute findAttribute(const porting::string &attrName, const porting::string &nodeNamespace, const XMLNsLookup nsLookupMode = XmlNsCaseSensitive) const;

    /**
     * Find and return a child attribute of this node
     * @param attrName The name of the attribute in question
     * @return The attribute in question (or an empty attribute)
     */
    XMLAttribute findAttribute(const porting::string &attrName) const;

    /**
     * Return the string value of the name of this node
     * @return the string value at this node
     */
    porting::string getName() const;

    /**
     * Return the string value at this node
     * @return the string value at this node
     */
    porting::string getChildValue() const;

    /**
     * Find the next sibling node with a specified name
     * @param nodeName The localname of the node we are looking for
     * @param nodeNamespace The namespace that the node name should be interpreted with
     * @param nsLookupMode Namespace names should be case-sensitive, but sometimes bad documents are created, disable the case-sensitivity (ns should be lower-case)
     * @return The located node (or an empty node)
     */
    XMLNode nextSibling(const porting::string &nodeName, const porting::string &nodeNamespace, const XMLNsLookup nsLookupMode = XmlNsCaseSensitive) const;

    /**
     * Find the previous sibling node with a specified name
     * @param nodeName The localname of the node we are looking for
     * @param nodeNamespace The namespace that the node name should be interpreted with
     * @param nsLookupMode Namespace names should be case-sensitive, but sometimes bad documents are created, disable the case-sensitivity (ns should be lower-case)
     * @return The located node (or an empty node)
     */
    XMLNode previousSibling(const porting::string &nodeName, const porting::string &nodeNamespace, const XMLNsLookup nsLookupMode = XmlNsCaseSensitive) const;

    /**
     * Find the next sibling node with a specified name
     * @param nodeName The name of the node we are looking for
     * @return The located node (or an empty node)
     */
    XMLNode nextSibling(const porting::string &nodeName) const;

    /**
     * Find the previous sibling node with a specified name
     * @param nodeName The name of the node we are looking for
     * @return The located node (or an empty node)
     */
    XMLNode previousSibling(const porting::string &nodeName) const;

    /**
     * Set the value of this node
     * @param value The value we want to set
     * @return A success flag
     */
    bool setValue(const porting::string &value);

    /**
     * Get and return the parent node of this node
     * @return The parent node of this node (or an empty node)
     */
    XMLNode getParent() const;

    /**
     * Find and return the first child of this node
     * @return The first child of this node (or an empty node)
     */
    XMLNode firstChild() const;

private:

    /// Internal xml node instance
    auto_ptr<XMLNodeImpl> m_xmlNodeImpl;
};

/**
 * XML document wrapper
 */
class XMLDocument {

public:
    
    /**
     * Construct an empty xml document
     */
    XMLDocument();
    ~XMLDocument();
    
    /**
     * Construct the document from a string of xml
     * @param xml A string of xml
     * @return A success flag
     */
    bool load(const porting::string &xml);

    /**
     * Construct the document from a null terminated character string of xml
     * This is here to save resources associated with creating a large porting::string of xml
     * @param xml A null terminated character string of xml
     * @return A success flag
     */
    bool load(const char * const xml);

    /**
     * Construct the document from a (potentially unterminated) buffer
     * @param buffer A memory block containing the xml data
     * @param bufferLen The length of valid data in the buffer
     * @return A success flag
     */
    bool loadBuffer(const char * const buffer, size_t bufferLen);

    /**
     * Load an xml document from a file
     * @fileName The full path to the file
     * @return A success flag
     */
    bool loadFile(const porting::string &fileName);

    /**
     * Determine if this is an empty document
     * @return A flag indicating whether this document is empty
     */
    bool empty() const;

    /**
     * Find and return a child node of this document
     * @param nodeName The localname of the node in question
     * @param nodeNamespace The namespace that the node name should be interpreted with
     * @param nsLookupMode Namespace names should be case-sensitive, but sometimes bad documents are created, disable the case-sensitivity (ns should be lower-case)
     * @return The node in question (or an empty node)
     */
    XMLNode findChild(const porting::string &nodeName, const porting::string &nodeNamespace, const XMLNsLookup nsLookupMode = XmlNsCaseSensitive) const;
    
    /**
     * Find and return a child node of this document
     * @param nodeName The name of the node in question
     * @return The node in question (or an empty node)
     */
    XMLNode findChildIgnoringNamespace(const porting::string &nodeName) const;

    /**
     * Append a child node to this document
     * @param nodeName The name of the node to append
     * @return The appended node
     */
    XMLNode appendChild(const porting::string &nodeName);

    /**
     * Append a copy of a given node to this document
     * @param node The node to copy
     * @return deepCopy A flag indicating to make a deep copy
     *          false: only the node attributes and node value are copied
     *          true:  the a full copy of the tree is made
     */
    XMLNode appendChild(const XMLNode &node, const bool deepCopy);
    
    /**
     * Return the document as a string
     * @return The xml document as a string
     */
    porting::string getDocumentAsString() const;

private:

    /// Internal xml document instance
    auto_ptr<XMLDocumentImpl> m_xmlDocumentImpl;
};

} // namespace porting

} // namespace abr

#endif
