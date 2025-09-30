/*
    Copyright (c) NDS Limited 2009

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

     Description:   SSM XML helper functions

*************************************************************************/

#ifndef _SSM_UPNP_XML_PRIVATE_H_
#define _SSM_UPNP_XML_PRIVATE_H_

/**@brief Append new child element and text node
   @param[in] parent_xml_node Parent xml node
   @param[in] child_element_name Child element name
   @param[in] text
*/
SYSTEM_STATUS SSM_UPNP_XML_AppendChildElementAndText(SYSTEMUTIL_XML_Node_t parent_xml_node,
                                       const char* child_element_name,
                                       const uint8_t* text);

/**@brief Append new child element with namespace
  @param[in] parent_xml_node Parent xml node
  @param[in] child_element_name Child element name
  @param[in] namespaceURI namespace URI
  @param[in] attribute_name name of the attribute to be created
  @param[in] attribute_value attribute value
  @param[out] child_element
*/
SYSTEM_STATUS SSM_UPNP_XML_AppendNewChildElementNS(SYSTEMUTIL_XML_Node_t parent_xml_node,
                                   SYSTEMUTIL_XML_Element_t *child_element,
                                   const uint8_t* child_element_name,
                                   const char* namespaceURI,
                                   const uint8_t* attribute_name,
                                   const uint8_t* attribute_value);

/**@brief Append new child element with namespace and text
   @param[in] parent_xml_node Parent xml node
   @param[in] child_element_name Child element name
   @param[in] namespaceURI namespace URI
   @param[in] attribute_name name of the attribute to be created
   @param[in] attribute_value attribute value
   @param[in] text
   @param[out] child_element
*/
SYSTEM_STATUS SSM_UPNP_XML_AppendNewChildElementNSWithText(SYSTEMUTIL_XML_Node_t parent_xml_node,
                                    const uint8_t* child_element_name,
                                    const char* namespaceURI,
                                    const uint8_t* attribute_name,
                                    const uint8_t* attribute_value,
                                    const uint8_t* text);


#ifdef SSM_THESE_COULD_BE_USEFUL_IN_FUTURE
void SSM_UPNP_XML_PrintfDoc(SYSTEMUTIL_XML_Document_t doc, SYSTEMUTIL_CTX_Context ctx, char *prefix_msg, ...);
void SSM_UPNP_XML_PrintElement(SYSTEMUTIL_XML_Element_t element, char* prefix_msg, ...);
#endif


#endif /* _SSM_UPNP_XML_PRIVATE_H_ */
