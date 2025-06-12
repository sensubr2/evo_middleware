#ifdef TESTER_ENABLE_WEB_INTERFACE

#include "WebInterface.h"

#include "WebInterfaceImpl.h"

#include <boost/asio.hpp>
#include <pion/PionPlugin.hpp>
#include <pion/net/WebServer.hpp>

WebInterface::WebInterface() : m_impl(new Impl()) {
}

WebInterface::~WebInterface() {
}

void WebInterface::run(const unsigned int port) {
    using namespace pion;
    using namespace pion::net;

    static const unsigned int DEFAULT_PORT = 8080;

    // used to keep track of web service name=value options
    typedef std::vector<std::pair<std::string, std::string> >    ServiceOptionsType;
    ServiceOptionsType service_options;
    
    // parse command line: determine port number, RESOURCE and WEBSERVICE
    boost::asio::ip::tcp::endpoint cfg_endpoint(boost::asio::ip::tcp::v4(), port);
    bool ssl_flag = false;
    
    // initialize log system (use simple configuration)
    PionLogger main_log(PION_GET_LOGGER("PionWebServer"));
    PionLogger pion_log(PION_GET_LOGGER("pion"));
    PION_LOG_SETLEVEL_INFO(main_log);
    PION_LOG_SETLEVEL_INFO(pion_log);
    PION_LOG_CONFIG_BASIC;
    
    try {
        // add the Pion plug-ins installation directory to our path
        try { PionPlugin::addPluginDirectory(PION_PLUGINS_DIRECTORY); }
        catch (PionPlugin::DirectoryNotFoundException&) {
            PION_LOG_WARN(main_log, "Default plug-ins directory does not exist: "
                << PION_PLUGINS_DIRECTORY);
        }

        // create a server for HTTP & add the Hello Service
        WebServer web_server(cfg_endpoint);

        web_server.addService("/", m_impl.get());
        
        // load a single web service using the command line arguments
        //web_server.loadService("abr", "abr");

        // startup the server
        web_server.start();

        // Hack, bodge.
        while (1) {
            Sleep(1000);
        }
        
    } catch (std::exception& e) {
        PION_LOG_FATAL(main_log, e.what());
    }
}

#endif // TESTER_ENABLE_WEB_INTERFACE

