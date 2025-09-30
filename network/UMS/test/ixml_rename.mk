#
# Including this makefile will cause the functions specified in CLASHING_IXML_FUNCS
# to be renamed to start with an underscore (_).
#
# The reason for doing this is to solve a link time issue where the ixml library
# included in SYSTEMUTIL gets included before mock_ixml causing the linker to use  
# the SYSTEMUTIL implementation instead of the mock_ixml one. 
# We cannot simply change the link order as this cause 'Multiple definition' errors 
# when linking due to the fact the SYSTEMUTIL ixml implementation has slightly 
# different prototypes for some functions which the linker doesn't like.
#
# The following shell snippet was run on the test/ixml/inc/ixml.h file to 
# generate the list of functions with some minor editing required:
#
# grep 'ixml[^(]\+(' ixml.h | sed 's/^.\?\(ixml[^(]\+\)(.\+/\1/'
#

CLASHING_IXML_FUNCS=\
    ixmlNode_getNodeName \
    ixmlNode_getNodeValue \
    ixmlNode_setNodeValue \
    ixmlNode_getNodeType \
    ixmlNode_getParentNode \
    ixmlNode_getChildNodes \
    ixmlNode_getFirstChild \
    ixmlNode_getLastChild \
    ixmlNode_getPreviousSibling \
    ixmlNode_getNextSibling \
    ixmlNode_getAttributes \
    ixmlNode_getOwnerDocument \
    ixmlNode_getNamespaceURI \
    ixmlNode_getPrefix \
    ixmlNode_getLocalName \
    ixmlNode_insertBefore \
    ixmlNode_replaceChild \
    ixmlNode_removeChild \
    ixmlNode_appendChild \
    ixmlNode_hasChildNodes \
    ixmlNode_cloneNode \
    ixmlNode_hasAttributes \
    ixmlNode_free \
    ixmlAttr_free \
    ixmlCDATASection_init \
    ixmlCDATASection_free \
    ixmlDocument_init \
    ixmlDocument_createDocumentEx \
    ixmlDocument_createDocument \
    ixmlDocument_createElementEx \
    ixmlDocument_createElement \
    ixmlDocument_createTextNodeEx \
    ixmlDocument_createTextNode \
    ixmlDocument_createCDATASectionEx \
    ixmlDocument_createCDATASection \
    ixmlDocument_createAttribute \
    ixmlDocument_createAttributeEx \
    ixmlDocument_getElementsByTagName \
    ixmlDocument_createElementNSEx \
    ixmlDocument_createElementNS \
    ixmlDocument_createAttributeNSEx \
    ixmlDocument_createAttributeNS \
    ixmlDocument_getElementsByTagNameNS \
    ixmlDocument_getElementById \
    ixmlDocument_free \
    ixmlDocument_importNode \
    ixmlElement_init \
    ixmlElement_getTagName \
    ixmlElement_getAttribute \
    ixmlElement_setAttribute \
    ixmlElement_removeAttribute \
    ixmlElement_getAttributeNode \
    ixmlElement_setAttributeNode \
    ixmlElement_removeAttributeNode \
    ixmlElement_getElementsByTagName \
    ixmlElement_getAttributeNS \
    ixmlElement_setAttributeNS \
    ixmlElement_removeAttributeNS \
    ixmlElement_getAttributeNodeNS \
    ixmlElement_setAttributeNodeNS \
    ixmlElement_getElementsByTagNameNS \
    ixmlElement_hasAttribute \
    ixmlElement_hasAttributeNS \
    ixmlElement_free \
    ixmlNamedNodeMap_getLength \
    ixmlNamedNodeMap_getNamedItem \
    ixmlNamedNodeMap_setNamedItem \
    ixmlNamedNodeMap_removeNamedItem \
    ixmlNamedNodeMap_item \
    ixmlNamedNodeMap_getNamedItemNS \
    ixmlNamedNodeMap_setNamedItemNS \
    ixmlNamedNodeMap_removeNamedItemNS \
    ixmlNamedNodeMap_free \
    ixmlNodeList_item \
    ixmlNodeList_length \
    ixmlNodeList_free \
    ixmlPrintDocument \
    ixmlPrintNode \
    ixmlDocumenttoString \
    ixmlNodetoString \
    ixmlRelaxParser \
    ixmlParseBuffer \
    ixmlParseBufferEx \
    ixmlLoadDocument \
    ixmlLoadDocumentEx \
    ixmlCloneDOMString \
    ixmlFreeDOMString \
    ixmlAttr_init \
    ixmlElement_setTagName \
    ixmlDocumentToStringFixedBuffer \
    ixmlNamedNodeMap_init \
    ixmlNamedNodeMap_addToNamedNodeMap \
    ixmlNodeList_init \
    ixmlNodeList_addToNodeList \
    ixmlNode_init \
    ixmlNode_compare \
    ixmlNode_setNodeName \
    ixmlNode_getElementsByTagName \
    ixmlNode_getElementsByTagNameNS \
    ixmlNode_setNodeProperties \
    ixml_membuf_init \
    ixml_membuf_destroy \
    ixml_membuf_assign \
    ixml_membuf_assign_str \
    ixml_membuf_append \
    ixml_membuf_insert \
    ixml_membuf_append_str \
    Parser_isValidXmlName \
    Parser_setErrorChar \
    Parser_LoadDocument \
    Parser_freeNodeContent \
    Parser_setNodePrefixAndLocalName


COMPONENT_CC_DEFINES+=\
    $(foreach func, $(CLASHING_IXML_FUNCS), $(func)=_$(func))

$(warning Renaming iXML functions to prevent a link time clash with SYSTEMUTIL_XML)
