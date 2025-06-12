#ifndef WEBINTERFACEIMPL_H
#define WEBINTERFACEIMPL_H

#ifdef TESTER_ENABLE_WEB_INTERFACE

#include "ResponseToRequest.h"
#include "WebInterface.h"
#include "XmlResponseDocument.h"

#include <pion/net/WebService.hpp>
#include <pion/net/HttpRequest.hpp>
#include <pion/net/TCPConnection.hpp>

#include <map>
#include <string>

/**
 * Web interface implementation.
 */
class WebInterface::Impl : public pion::net::WebService {
public:
    /// Typedef for handler functors.
    typedef ResponseToRequestPtr (Impl::*HandleOperationMemFun)(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);

    /**
     * Register all handlers and map static objects for HTTP serving.
     */
    Impl();
    /**
     * Destructor.
     */
    virtual ~Impl();

    /**
     * PION request handler.
     * Routes requests to the mapped handler, or generated a 404 response for unmapped requests.
     * @param request The request details.
     * @param tcp_conn The TCP connection.
     */
    virtual void operator()(
        pion::net::HTTPRequestPtr& request,
        pion::net::TCPConnectionPtr& tcp_conn);

private:
    /// Forward of class to handle registration of request handlers.
    class HandlerRegistration;

    //
    // API, user interface and general file serving handlers.
    //

    ResponseToRequestPtr handleApiDocRequest(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handleMain(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handle404Request(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr serveFile(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr &tcp_conn);
    ResponseToRequestPtr handleGetContent(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr &tcp_conn);

    //
    // Session management, session state query handlers and log query.
    //

    ResponseToRequestPtr handleCreateSession(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handleDestroySession(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handleListSessions(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handleGetLog(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handleGetStatistics(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);

    //
    // Simple user interface handlers (stop, pause, play, etc).
    //
    ResponseToRequestPtr handleSetOutput(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handleRewind(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handlePause(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handleStop(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handlePlay(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handleFastForward(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);

    //
    // Provide direct access to the underlying ABR API calls.
    //

    ResponseToRequestPtr handleDirectApiAbrSetSourceURI(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handleDirectApiAbrSetNextSourceURI(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handleDirectApiAbrStart(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handleDirectApiAbrStop(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handleDirectApiAbrPause(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handleDirectApiAbrResume(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handleDirectApiAbrSeek(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handleDirectApiAbrGetCurrentPosition(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handleDirectApiAbrGetLastSeekPosition(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handleDirectApiAbrTriggerSubchannelRefresh(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handleDirectApiAbrSetTuneTime(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handleDirectApiAbrHandleDecoderUnderflow(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);
    ResponseToRequestPtr handleDirectApiAbrNotifyPreProcessingComplete(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn);

    /**
     * Add the session list XML to a response document.
     * @param response The response document to append the session list XML fragment.
     */
    static void addSessionListXml(XmlResponseDocumentPtr &response);

    /// A shared pointer for the handler registration.
    boost::shared_ptr<HandlerRegistration> m_handlerRegistration;
};

#endif // ifdef TESTER_ENABLE_WEB_INTERFACE

#endif
