#ifdef TESTER_ENABLE_WEB_INTERFACE

#include "XmlResponseDocument.h"

#include <pion/net/HTTPResponseWriter.hpp>

#include <boost/assign.hpp>

#include <sstream>

XmlResponseDocument::XmlResponseDocument(pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr &tcpConnection) : m_request(request), m_tcpConnection(tcpConnection) {
}

XmlResponseDocument::~XmlResponseDocument() {
    static std::map<Response, const char *> responses =
        boost::assign::map_list_of
          (RESPONSE_OK, "OK")
          (RESPONSE_ERROR, "ERROR");

    pion::net::HTTPResponseWriterPtr writer(
        pion::net::HTTPResponseWriter::create(m_tcpConnection, *m_request, boost::bind(&pion::net::TCPConnection::finish, m_tcpConnection)));
    writer->write("<?xml version='1.0' encoding='UTF-8'?>\n");
    writer->write(std::string("<") + response::tag + " " + response::attributes::result + "='" + responses[m_response] + "'" + generateAttributeString() + ">\n");

    for (FragmentCollectionType::const_iterator i = m_xmlFragments.begin(); i != m_xmlFragments.end(); ++i) {
        writer->write(*i);
    }
  
    writer->write("</response>\n");
    writer->send();
}

void XmlResponseDocument::setResponse(const Response response) {
    m_response = response;
}

std::string XmlResponseDocument::generateAttributeString() const {
    std::ostringstream attrStr;

    for (AttributeMapType::const_iterator i = m_attributes.begin(); i != m_attributes.end(); ++i) {
        attrStr << " " << i->first << "='" << i->second << "'";
    }

    return attrStr.str();
}

void XmlResponseDocument::addAttribute(const std::string &attributeName, const std::string &attributeValue) {
    m_attributes.insert(std::make_pair(attributeName, attributeValue));
}

void XmlResponseDocument::addPayloadXmlFragment(const std::string &xmlFragment) {
    m_xmlFragments.push_back(xmlFragment);
}

#endif // TESTER_ENABLE_WEB_INTERFACE

