#ifndef XMLRESPONSEDOCUMENT_H
#define XMLRESPONSEDOCUMENT_H

#ifdef TESTER_ENABLE_WEB_INTERFACE

#include "Primitive.h"
#include "ResponseToRequest.h"

#include <pion/net/HTTPRequest.hpp>
#include <pion/net/TCPConnection.hpp>

#include <map>
#include <string>

namespace response {
    /// Top level response tag.
    static const std::string tag = "response";

    namespace attributes {
        /// Top level response attribute.
        static const std::string result = "result";
        /// Top level response message for errors.
        static const std::string message = "message";
    }

    namespace apidocs {
        /// API docs tag.
        static const std::string tag = "apidocs";

        namespace api {
            /// API entry tag.
            static const std::string tag = "api";

            namespace attributes {
                /// URI tag.
                static const std::string uri = "uri";
                /// Description tag.
                static const std::string description = "description";
            }

            namespace param {
                /// Param tag.
                static const std::string tag = "param";
                namespace attributes {
                    /// Parameter name attribute.
                    static const std::string name = "name";
                    /// Mandatory flag.
                    static const std::string mandatory = "mandatory";
                    /// Description tag.
                    static const std::string description = "description";
                }
            }
        }
    }

    namespace sessionlist {
        /// Session list tag.
        static const std::string tag = "sessionlist";

        namespace session {
            /// Session tag.
            static const std::string tag = "session";

            namespace attributes {
                /// Session name attribute.
                static const std::string name = "name";
            }
        }
    }

    namespace current_position {
        /// Current position tag.
        static const std::string tag = "current_position";

        namespace attributes {
            /// Position value attribute.
            static const std::string value = "value";
            /// Formatted time output.
            static const std::string formatted = "formatted";
        }
    }

    namespace session_details {
        /// Session details tag.
        static const std::string tag = "session_details";

        namespace attributes {
            /// Versioning serial number attribute.
            static const std::string serial = "serial";
        }

        namespace session_data {
            /// Session data tag.
            static const std::string tag = "session_data";

            namespace attributes {
                /// Session name attribute.
                static const std::string name = "name";
                /// Session asset type attribute.
                static const std::string asset_type = "asset_type";
                /// Session asset type (formatted) attribute.
                static const std::string asset_type_formatted = "asset_type_formatted";
                /// Session duration attribute.
                static const std::string asset_duration = "asset_duration";
                /// Session duration (formatted) attribute.
                static const std::string asset_duration_formatted = "asset_duration_formatted";
                /// Session status attribute.
                static const std::string last_status = "last_status";
                /// Session status (formatted) attribute.
                static const std::string last_status_formatted = "last_status_formatted";
                /// Statistics exposed from session.
                static const std::string buffer_level_bytes = "buffer_level_bytes";
                /// Statistics exposed from session.
                static const std::string buffer_duration = "buffer_duration";
                /// Statistics exposed from session.
                static const std::string observed_bitrate = "observed_bitrate";
                /// Statistics exposed from session.
                static const std::string downloaded_chunk_no = "downloaded_chunk_no";
                /// Statistics exposed from session.
                static const std::string decoder_chunk_no = "decoder_chunk_no";
                /// Statistics exposed from session.
                static const std::string downloaded_chunk_size = "downloaded_chunk_size";
                /// Statistics exposed from session.
                static const std::string decoder_chunk_size = "decoder_chunk_size";
                /// Statistics exposed from session.
                static const std::string downloaded_chunk_bitrate = "downloaded_chunk_bitrate";
                /// Statistics exposed from session.
                static const std::string decoder_chunk_bitrate = "decoder_chunk_bitrate";
                /// Statistics exposed from session.
                static const std::string downloaded_chunk_observed_bitrate = "downloaded_chunk_observed_bitrate";
                /// Statistics exposed from session.
                static const std::string decoder_chunk_observed_bitrate = "decoder_chunk_observed_bitrate";
            }
        }
    }
}

/**
 * XMLHTTPRequest response document.
 */
class XmlResponseDocument : public ResponseToRequest {
public:
    enum Response {
        /// Response is very good.
        RESPONSE_OK,
        /// Response is very bad.
        RESPONSE_ERROR
    };

    /**
     * Construct a new response document.
     * @param request The request object.
     * @param tcpConnection The TCP connection associated with the request.
     */
    XmlResponseDocument(pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr &tcpConnection);

    /**
     * Close and publish the document.
     */
    virtual ~XmlResponseDocument();

    /**
     * Set the response to the document.
     * @param response The response.
     */
    void setResponse(const Response response);

    /**
     * Add an attribute to the response document top level tag.
     * @param attributeName The name of the attribute.
     * @param attributeValue Have a guess.
     */
    void addAttribute(const std::string &attributeName, const std::string &attributeValue);
    
    /**
     * Attach an xml fragment to the payload.
     * @param xmlFragment The xml fragment to attach to the payload.
     */
    void addPayloadXmlFragment(const std::string &xmlFragment);

private:
    /**
     * Generate and return the top level response attributes string.
     * @return A string containing all the attributes, prepended with a space.
     */
    std::string generateAttributeString() const;

    /// A typedef for the XML fragment list.
    typedef std::vector<std::string> FragmentCollectionType;
    /// A map for the attributes associated with the tag.
    typedef std::multimap<std::string, std::string> AttributeMapType;
    /// The TCP connection associated with the connection.
    pion::net::TCPConnectionPtr m_tcpConnection;
    /// The HTTP request associated with the response.
    pion::net::HTTPRequestPtr m_request;
    /// The response to send, happy by default.
    Primitive<Response, RESPONSE_OK> m_response;
    /// The attributes to append to the response.
    AttributeMapType m_attributes;
    /// A collection of the XML payload fragments.
    FragmentCollectionType m_xmlFragments;
};

/// A typedef for an XmlResponseDocument shared_ptr.
typedef boost::shared_ptr<XmlResponseDocument> XmlResponseDocumentPtr;

#endif // TESTER_ENABLE_WEB_INTERFACE

#endif
