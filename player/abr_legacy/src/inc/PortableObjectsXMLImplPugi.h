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

#ifndef PORTABLEOBJECTSXMLPUGIIMPL_H
#define PORTABLEOBJECTSXMLPUGIIMPL_H

#ifdef ABR_USE_PUGI_XML

#include "pugixml.hpp"

namespace legacy_abr {

namespace porting {

/**
 * A class to wrap the implementation details of pugi:xml_attribue
 */
class XMLAttributeImpl {
public:
    
    /**
     * Default constructor
     */
    XMLAttributeImpl();
    
    /**
     * Construct from a pugi attribute
     * @param pugiAttribute The pugi attribute
     */
    XMLAttributeImpl(const pugi::xml_attribute &pugiAttribute);
    
    /**
     * Copy constructor
     * @param xmlAttributeImpl The XMLAttributeImpl to copy from
     */
    XMLAttributeImpl(const XMLAttributeImpl &xmlAttributeImpl);
    
    /**
     * Construct from an XMLAttribute
     * @param xmlAttribute The XMLAttribute
     */
    XMLAttributeImpl(const XMLAttribute &xmlAttribute);
    
private:

    /// Allow access to XMLAttribute
    friend class XMLAttribute;
    
    /// The underlying pugi attribute
    pugi::xml_attribute m_pugiAttribute;
};

/**
 * A class to wrap the implementation details of pugi:xml_node
 */
class XMLNodeImpl {
public:
    
    /**
     * Default constructor
     */
    XMLNodeImpl();
    
    /**
     * Construct from a pugi node
     * @param pugiNode The pugi node
     */
    XMLNodeImpl(const pugi::xml_node &pugiNode);
    
    /**
     * Copy constructor
     * @param xmlNodeImpl The XMLNodeImpl to copy from
     */
    XMLNodeImpl(const XMLNodeImpl &xmlNodeImpl);
    
    /**
     * Construct from an XMLNode
     * @param xmlNode The XMLNode
     */
    XMLNodeImpl(const XMLNode &xmlNode);
    
private:

    /// Allow access to XMLNode
    friend class XMLNode;
    
    /// The underlying pugi node
    pugi::xml_node m_pugiNode;
};

/**
 * A class to wrap the implementation details of pugi:xml_document
 */
class XMLDocumentImpl {
private:
    friend class XMLDocument;
    pugi::xml_document m_pugiDocument;
};

/**
 * A class to implement a function object for some pugixml interfaces
 */
class PugiSearchByName {
public:
    
    /**
     * Constructor
     * @param name The name of a required xml node or attribute
     */
    explicit PugiSearchByName(const porting::string &name);

    /**
     * Test for equality against an attribute
     * @param attr An attribute we are testing against
     */
    bool operator()(const pugi::xml_attribute &attr) const;

    /**
     * Test for equality against an element
     * @param attr An element we are testing against
     */
    bool operator()(const pugi::xml_node &node) const;

private:
    porting::string m_name;
};
    
}   // namespace porting

}   // namespace abr

#endif  // ABR_USE_PUGI_XML

#endif  // PORTABLEOBJECTSXMLPUGIIMPL_H
