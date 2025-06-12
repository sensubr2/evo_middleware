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

#ifdef ABR_USE_PUGI_XML

#include "PortableObjectsXML.h"
#include "PortableObjectsXMLImplPugi.h"
#include "StringOverlay.h"

#include "pugixml.hpp"

namespace abr {

namespace porting {

// Constants used when creating the DASH MPD
static const porting::string xmlIndent("\x09");

// XML namespace constants - specification requires these even if not formally declared
static const porting::map<porting::string, porting::string> hardcodedNamespaces = porting::map_list_of<porting::string, porting::string>
    ("xml", "http://www.w3.org/XML/1998/namespace")
    ("xmlns", "http://www.w3.org/2000/xmlns/");

/**
 * A structure that stores overlays of a qualified XML name
 * @note: should not outlive the string it was constructed from
 */
struct Name
{
    StringOverlay prefix;
    StringOverlay localName;
};

/**
 * XML Namespace helper
 * Converts qualified name into prefix and local parts, eg "pre:name" is split into "pre" and "name"
 * @param qname Xml node or attribute name
 * @returns structure holding overlays of the given string with the prefix part of the name, or an empty prefix, and the local part of the name
 */
Name SplitQName(const porting::string& qname);
/**
 * XML Namespace helper
 * Recursively searches for a namespace declaration that defines a given prefix
 * @param name Xml node to start the search from
 * @param prefix The namespace prefix we are looking for
 * @param useDefaultNamespace Flag that allows default namespace declarations to be used for empty prefixes (otherwise the empty namespace '' is used for empty prefixes)
 * @returns the namespace that is found
 */
porting::string getNamespaceNameFromPrefix(const pugi::xml_node &node, const StringOverlay& prefix, const bool useDefaultNamespace);

Name SplitQName(const porting::string& qname) {
    const porting::string::size_type colonOffset = qname.find(':');
    Name name;
    if(colonOffset != porting::string::npos) {
        name.prefix = StringOverlay(qname.c_str(), colonOffset);
        name.localName = StringOverlay(qname.c_str() + colonOffset+1, qname.size() - (colonOffset+1));
    } else {
        name.prefix = StringOverlay();
        name.localName = StringOverlay(qname.c_str(), qname.size());
    }
    return name;
}

porting::string getNamespaceNameFromPrefix(const pugi::xml_node &node, const StringOverlay& prefix, const bool useDefaultNamespace) {

    if(!useDefaultNamespace && prefix.empty()) {
        // an empty prefix means we need the default namespace
        // attributes ignore the default namespace
        return porting::string();
    }
    // some namespace prefixes are reserved by the XML standard, and do not need to be declared
    for(porting::map<porting::string, porting::string>::const_iterator hardcoded = hardcodedNamespaces.begin(); hardcoded != hardcodedNamespaces.end(); ++hardcoded) {
        if(prefix == hardcoded->first) {
            return hardcoded->second;
        }
    }

    bool foundNamespace = false;
    porting::string namespaceName;
    for(pugi::xml_attribute_iterator attr = node.attributes_begin(); attr != node.attributes_end(); ++attr) {
        StringOverlay attributeName(attr->name(), strlen(attr->name()));
        if(attributeName.find("xmlns") == attributeName.begin()) {
            if(attributeName.find("xmlns:") == attributeName.begin()) {
                if(attributeName.substr(attributeName.begin() + 6) == prefix) {
                    // matched prefix
                    namespaceName = attr->value();
                    foundNamespace = true;
                    break;
                }
            } else {
                if(useDefaultNamespace && attributeName == "xmlns") {
                    // default namespace declaration
                    if(prefix.empty()) {
                        namespaceName = attr->value();
                        foundNamespace = true;
                        break;
                    }
                } else {
                    // bad content
                }
            }
        }
    }
    if(!foundNamespace) {
        // Not found the right namespace yet, try the parent node
        const pugi::xml_node parent = node.parent();
        if(parent && (parent.root() != parent)) {
            return getNamespaceNameFromPrefix(parent, prefix, useDefaultNamespace);
        }
    }
    return namespaceName;
}

XMLAttributeImpl::XMLAttributeImpl() {
}

XMLAttributeImpl::XMLAttributeImpl(const pugi::xml_attribute &pugiAttribute) :
    m_pugiAttribute(pugiAttribute) {
}

XMLAttributeImpl::XMLAttributeImpl(const XMLAttributeImpl &xmlAttributeImpl) :
    m_pugiAttribute(xmlAttributeImpl.m_pugiAttribute) {
}

XMLAttributeImpl::XMLAttributeImpl(const XMLAttribute &xmlAttribute) :
    m_pugiAttribute(xmlAttribute.getXMLAttributeImpl()->m_pugiAttribute) {
}

XMLNodeImpl::XMLNodeImpl() {
}

XMLNodeImpl::XMLNodeImpl(const pugi::xml_node &pugiNode) :
    m_pugiNode(pugiNode) {
}

XMLNodeImpl::XMLNodeImpl(const XMLNodeImpl &xmlNodeImpl) :
    m_pugiNode(xmlNodeImpl.m_pugiNode) {
}

XMLNodeImpl::XMLNodeImpl(const XMLNode &xmlNode) :
    m_pugiNode(xmlNode.getXMLNodeImpl()->m_pugiNode) {
}

XMLAttribute::XMLAttribute() :
    m_xmlAttributeImpl(new XMLAttributeImpl()) {
}

XMLAttribute::XMLAttribute(const XMLAttributeImpl &xmlAttributeImpl) :
    m_xmlAttributeImpl(new XMLAttributeImpl(xmlAttributeImpl)) {
}

XMLAttribute::XMLAttribute(const XMLAttribute &xmlAttribute) :
    m_xmlAttributeImpl(new XMLAttributeImpl(xmlAttribute)) {
}

XMLAttribute::~XMLAttribute() {
}
    
XMLAttribute &XMLAttribute::operator=(const XMLAttributeImpl &xmlAttributeImpl) {
    m_xmlAttributeImpl->m_pugiAttribute = xmlAttributeImpl.m_pugiAttribute;
    return *this;
}

XMLAttribute &XMLAttribute::operator=(const XMLAttribute &xmlAttribute) {
    m_xmlAttributeImpl->m_pugiAttribute = xmlAttribute.m_xmlAttributeImpl->m_pugiAttribute;
    return *this;
}

const auto_ptr<XMLAttributeImpl> &XMLAttribute::getXMLAttributeImpl() const {
    return m_xmlAttributeImpl;
}

porting::string XMLAttribute::valueAsString() const {
    return m_xmlAttributeImpl->m_pugiAttribute.value();
}

unsigned int XMLAttribute::valueAsUint() const {
    return m_xmlAttributeImpl->m_pugiAttribute.as_uint();
}

int XMLAttribute::valueAsInt() const {
    return m_xmlAttributeImpl->m_pugiAttribute.as_int();
}

bool XMLAttribute::valueAsBool() const {
    return m_xmlAttributeImpl->m_pugiAttribute.as_bool();
}

double XMLAttribute::valueAsDouble() const {
    return m_xmlAttributeImpl->m_pugiAttribute.as_double();
}

bool XMLAttribute::setValue(const porting::string &value) {
    return m_xmlAttributeImpl->m_pugiAttribute.set_value(value.c_str());
}

bool XMLAttribute::setValue(const bool value) {
    return m_xmlAttributeImpl->m_pugiAttribute.set_value(value);
}

bool XMLAttribute::setValue(const abr::porting::uint64_t value) {
#ifdef PUGIXML_HAS_LONG_LONG
    return m_xmlAttributeImpl->m_pugiAttribute.set_value(static_cast<unsigned long long>(value));
#else
    return m_xmlAttributeImpl->m_pugiAttribute.set_value(static_cast<unsigned int>(value));
#endif
}

bool XMLAttribute::setValue(const abr::porting::int64_t value) {
#ifdef PUGIXML_HAS_LONG_LONG
    return m_xmlAttributeImpl->m_pugiAttribute.set_value(static_cast<long long>(value));
#else
    return m_xmlAttributeImpl->m_pugiAttribute.set_value(static_cast<int>(value));
#endif
}

bool XMLAttribute::setValue(const int32_t value) {
    return m_xmlAttributeImpl->m_pugiAttribute.set_value(value);
}

bool XMLAttribute::setValue(const uint32_t value) {
    return m_xmlAttributeImpl->m_pugiAttribute.set_value(value);
}

bool XMLAttribute::empty() const {
    return m_xmlAttributeImpl->m_pugiAttribute.empty();
}

XMLNode::XMLNode() :
    m_xmlNodeImpl(new XMLNodeImpl) {
}

XMLNode::XMLNode(const XMLNodeImpl &xmlNodeImpl) :
    m_xmlNodeImpl(new XMLNodeImpl(xmlNodeImpl)) {
}

XMLNode::XMLNode(const XMLNode &xmlNode) :
    m_xmlNodeImpl(new XMLNodeImpl(xmlNode)) {
}

XMLNode::~XMLNode() {
}

XMLNode &XMLNode::operator=(const XMLNodeImpl &xmlNodeImpl) {
    m_xmlNodeImpl->m_pugiNode = xmlNodeImpl.m_pugiNode;
    return *this;
}
    
XMLNode &XMLNode::operator=(const XMLNode &xmlNode) {
    m_xmlNodeImpl->m_pugiNode = xmlNode.m_xmlNodeImpl->m_pugiNode;
    return *this;
}

const auto_ptr<XMLNodeImpl> &XMLNode::getXMLNodeImpl() const {
    return m_xmlNodeImpl;
}
    
XMLAttribute XMLNode::appendAttribute(const porting::string &attrName) {
    return XMLAttribute(XMLAttributeImpl(m_xmlNodeImpl->m_pugiNode.append_attribute(attrName.c_str())));
}

XMLNode XMLNode::appendChild(const porting::string &nodeName) {
    return XMLNode(XMLNodeImpl(m_xmlNodeImpl->m_pugiNode.append_child(nodeName.c_str())));
}

XMLNode XMLNode::appendChild(const XMLNode &node, const bool deepCopy) {
    
    // Append a child node with the same name and value
    XMLNode child = appendChild(node.getName());
    child.setValue(node.getChildValue());

    // Copy all the attributes at the node
    for (pugi::xml_attribute_iterator iter = node.m_xmlNodeImpl->m_pugiNode.attributes_begin(); iter != node.m_xmlNodeImpl->m_pugiNode.attributes_end(); ++iter) {
        porting::string name(iter->name());
        porting::string value(iter->value());
        child.appendAttribute(name).setValue(value);
    }

    // Recurse through the child nodes if required
    if (deepCopy) {
        for (pugi::xml_node_iterator iter = node.m_xmlNodeImpl->m_pugiNode.begin(); iter != node.m_xmlNodeImpl->m_pugiNode.end(); ++iter) {
            child.appendChild(XMLNodeImpl(*iter), deepCopy);
        }
    }

    return child;
}

bool XMLNode::empty() const {
    return m_xmlNodeImpl->m_pugiNode.empty();
}

porting::string XMLNode::getContentAsString()const {
     /// Class used by pugixml to write the document to a string
    class xml_string_writer: public pugi::xml_writer
    {
    public:
        /// An internal string to concatenate chunks of the xml document
        porting::string result;
        /**
         * Function called by pugixml when writing a node to a buffer
         * @param data The current chunk of data to be written
         * @param size The length of data
         */
        virtual void write(const void* data, size_t size)
        {
            result.append(static_cast<const char*>(data), size);
        }
    };
    xml_string_writer writer;

    for(pugi::xml_node_iterator iter = m_xmlNodeImpl->m_pugiNode.begin(); iter != m_xmlNodeImpl->m_pugiNode.end(); ++iter){
        iter->print(writer, PUGIXML_TEXT("\t"), pugi::format_raw, pugi::encoding_auto, 0);
    }
    return writer.result;
}

XMLNode XMLNode::findChild(const porting::string &nodeName, const porting::string &nodeNamespace,  const XMLNsLookup nsLookupMode) const {
    XMLNode node;
    pugi::xml_node pugiNode = m_xmlNodeImpl->m_pugiNode.find_child(PugiSearchForNodeByNameAndNamespace(nodeName, nodeNamespace, (nsLookupMode == XmlNsCaseInsensitive)));
    if (!pugiNode.empty()) {
        node = XMLNodeImpl(pugiNode);
    }
    return node;
}

XMLNode XMLNode::findChildIgnoringNamespace(const porting::string &nodeName) const {
    XMLNode node;
    pugi::xml_node pugiNode = m_xmlNodeImpl->m_pugiNode.find_child(PugiSearchByName(nodeName));
    if (!pugiNode.empty()) {
        node = XMLNodeImpl(pugiNode);
    }
    return node;
}

XMLAttribute XMLNode::findAttribute(const porting::string &attrName, const porting::string &nodeNamespace,  const XMLNsLookup nsLookupMode) const {
    XMLAttribute attr;
    pugi::xml_attribute pugiAttr = m_xmlNodeImpl->m_pugiNode.find_attribute(PugiSearchForAttributeByNameAndNamespace(m_xmlNodeImpl->m_pugiNode, attrName, nodeNamespace, (nsLookupMode == XmlNsCaseInsensitive)));
    if (!pugiAttr.empty()) {
        attr = XMLAttributeImpl(pugiAttr);
    }
    return attr;
}

XMLAttribute XMLNode::findAttribute(const porting::string &attrName) const {
    XMLAttribute attr;
    pugi::xml_attribute pugiAttr = m_xmlNodeImpl->m_pugiNode.find_attribute(PugiSearchByName(attrName));
    if (!pugiAttr.empty()) {
        attr = XMLAttributeImpl(pugiAttr);
    }
    return attr;
}

porting::string XMLNode::getName() const {
    return m_xmlNodeImpl->m_pugiNode.name();
}

porting::string XMLNode::getChildValue() const {
    return m_xmlNodeImpl->m_pugiNode.child_value();
}

XMLNode XMLNode::nextSibling(const porting::string &nodeName, const porting::string &nodeNamespace,  const XMLNsLookup nsLookupMode) const {
    PugiSearchForNodeByNameAndNamespace matcher(nodeName, nodeNamespace, (nsLookupMode == XmlNsCaseInsensitive));
    pugi::xml_node node = m_xmlNodeImpl->m_pugiNode.next_sibling();
    while(node) {
        if(matcher(node)) {
            break;
        }
        node = node.next_sibling();
    }
    return XMLNodeImpl(node);
}

XMLNode XMLNode::previousSibling(const porting::string &nodeName, const porting::string &nodeNamespace,  const XMLNsLookup nsLookupMode) const {
    PugiSearchForNodeByNameAndNamespace matcher(nodeName, nodeNamespace, (nsLookupMode == XmlNsCaseInsensitive));
    pugi::xml_node node = m_xmlNodeImpl->m_pugiNode.previous_sibling();
    while(node) {
        if(matcher(node)) {
            break;
        }
        node = node.previous_sibling();
    }
    return XMLNodeImpl(node);
}

XMLNode XMLNode::nextSibling(const porting::string &nodeName) const {
    return XMLNodeImpl(m_xmlNodeImpl->m_pugiNode.next_sibling(nodeName.c_str()));
}

XMLNode XMLNode::previousSibling(const porting::string &nodeName) const {
    return XMLNodeImpl(m_xmlNodeImpl->m_pugiNode.previous_sibling(nodeName.c_str()));
}

bool XMLNode::setValue(const porting::string &value) {
    return m_xmlNodeImpl->m_pugiNode.set_value(value.c_str());
}

XMLNode XMLNode::getParent() const {
    return XMLNodeImpl(m_xmlNodeImpl->m_pugiNode.parent());
}

XMLNode XMLNode::firstChild() const {
    return XMLNodeImpl(m_xmlNodeImpl->m_pugiNode.first_child());
}

XMLDocument::XMLDocument() :
    m_xmlDocumentImpl(new XMLDocumentImpl) {
}

XMLDocument::~XMLDocument() {
}

bool XMLDocument::load(const porting::string &xml) {
    pugi::xml_parse_result parseResult = m_xmlDocumentImpl->m_pugiDocument.load(xml.c_str(), pugi::parse_default);
    return parseResult;
}

bool XMLDocument::load(const char * const xml) {
    pugi::xml_parse_result parseResult = m_xmlDocumentImpl->m_pugiDocument.load(xml, pugi::parse_default);
    return parseResult;
}

bool  XMLDocument::loadBuffer(const char * const buffer, size_t bufferLen) {
    pugi::xml_parse_result parseResult = m_xmlDocumentImpl->m_pugiDocument.load_buffer(buffer, bufferLen, pugi::parse_default);
    return parseResult;
}

bool XMLDocument::loadFile(const porting::string &path) {
    return m_xmlDocumentImpl->m_pugiDocument.load_file(path.c_str(), pugi::parse_default, pugi::encoding_auto);
}

bool XMLDocument::empty() const {
    return m_xmlDocumentImpl->m_pugiDocument.empty();
}

XMLNode XMLDocument::findChild(const porting::string &nodeName, const porting::string &nodeNamespace,  const XMLNsLookup nsLookupMode) const {
    XMLNode node;
    pugi::xml_node pugiNode = m_xmlDocumentImpl->m_pugiDocument.find_child(PugiSearchForNodeByNameAndNamespace(nodeName, nodeNamespace, (nsLookupMode == XmlNsCaseInsensitive)));
    if (!pugiNode.empty()) {
        node = XMLNodeImpl(pugiNode);
    }
    return node;
}

XMLNode XMLDocument::findChildIgnoringNamespace(const porting::string &nodeName) const {
    XMLNode node;
    pugi::xml_node pugiNode = m_xmlDocumentImpl->m_pugiDocument.find_child(PugiSearchByName(nodeName));
    if (!pugiNode.empty()) {
        node = XMLNodeImpl(pugiNode);
    }
    return node;
}

XMLNode XMLDocument::appendChild(const porting::string &nodeName) {
    return XMLNodeImpl(m_xmlDocumentImpl->m_pugiDocument.append_child(nodeName.c_str()));
}

XMLNode XMLDocument::appendChild(const XMLNode &node, const bool deepCopy) {
    pugi::xml_node pugi_xml_node (m_xmlDocumentImpl->m_pugiDocument);
    XMLNodeImpl node_impl (pugi_xml_node);
    XMLNode root (node_impl);
    return root.appendChild(node, deepCopy);
}

porting::string XMLDocument::getDocumentAsString() const {

    /// Class used by pugixml to write the document to a string
    class XMLWriter : public pugi::xml_writer {
    public:
        /**
         * Function called by pugixml when writing a document to a buffer
         * @param data The current chunk of data to be written
         * @param size The length of data
         */
        virtual void write(const void* data, size_t size) {
            porting::string nextBit;
            nextBit.assign(static_cast<const char*>(data), size);
            m_result += nextBit;
        }

        /// An internal string to concatenate chunks of the xml document
        porting::string m_result;
    };

    //Write the document to the string
    XMLWriter writer;
    m_xmlDocumentImpl->m_pugiDocument.save(writer, xmlIndent.c_str(), pugi::format_default, pugi::encoding_auto);
    return writer.m_result;
}

PugiSearchByName::PugiSearchByName(const porting::string &name)
    : m_name(name)
{
}

bool PugiSearchByName::operator()(const pugi::xml_attribute &attr) const {
    return m_name == attr.name();
}

bool PugiSearchByName::operator()(const pugi::xml_node &node) const {
    return m_name == node.name();
}

PugiSearchForNodeByNameAndNamespace::PugiSearchForNodeByNameAndNamespace(const porting::string &name, const porting::string &ns, const bool caseInsensitive)
    : m_name(name)
    , m_ns(ns)
    , m_caseInsensitive(caseInsensitive)
{
}

bool PugiSearchForNodeByNameAndNamespace::operator()(const pugi::xml_node &node) const {
    const porting::string qname = node.name();
    const Name name = SplitQName(qname);
    bool match = false;
    if(name.localName == m_name) {
        porting::string ns = getNamespaceNameFromPrefix(node, name.prefix, true);
        if(m_caseInsensitive && !ns.empty()) {
            ns = to_lower_copy(ns);
        }
        match = (m_ns == ns);
    }
    return match;
}

PugiSearchForAttributeByNameAndNamespace::PugiSearchForAttributeByNameAndNamespace(const pugi::xml_node &node, const porting::string &name, const porting::string &ns, const bool caseInsensitive)
    : m_node(node)
    , m_name(name)
    , m_ns(ns)
    , m_caseInsensitive(caseInsensitive)
{
}
bool PugiSearchForAttributeByNameAndNamespace::operator()(const pugi::xml_attribute &attr) const {
    const porting::string qname = attr.name();
    const Name name = SplitQName(qname);
    bool match = false;
    if(name.localName == m_name) {
        porting::string ns = getNamespaceNameFromPrefix(m_node, name.prefix, false);
        if(m_caseInsensitive && !ns.empty()) {
            ns = to_lower_copy(ns);
        }
        match = (m_ns == ns);
    }
    return match;
}

}   // namespace porting

}   // namespace abr // LCOV_EXCL_LINE

#endif  //#ifdef ABR_USE_PUGI_XML 
