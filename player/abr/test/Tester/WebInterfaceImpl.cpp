#ifdef TESTER_ENABLE_WEB_INTERFACE

#include "WebInterfaceImpl.h"

#include "ABR.h" // For ABR_SESSION_CONFIG
#include "AbrSession.h"
#include "AbrSessionFactory.h"
#include "HandlerRegistration.h"
#include "XmlResponseDocument.h"

#include <pion/net/HTTPResponseWriter.hpp>

#include <boost/assign.hpp>
#include <boost/filesystem.hpp>
#include <boost/make_shared.hpp>
#include <boost/system/error_code.hpp>
#include <boost/thread.hpp>

#include <iostream>
#include <vector>

static const char *webFilesDir = "webfiles";

struct ResponseAlreadySent : ResponseToRequest {};

/**
 * Something to throw if the API call is incorrect.
 */
struct QueryError {
    /**
     * Describes an API call exception.
     * @param queryField The field which caused the error.
     * @param queryError A description of the error that occurred.
     */
    QueryError(const std::string queryField, const std::string queryError) : m_errorField(queryField), m_errorMessage(queryError) {
    }

    /// The field which caused the error.
    std::string m_errorField;
    /// An error message.
    std::string m_errorMessage;
};

/**
 * Format a time duration in milliseconds to a string.
 * @param timeVal The time duration in milliseconds.
 * @return A string representing the time provided.
 */
std::string formatTime(const int timeVal) {
    std::string formattedTime = "";

    int modifiedTime = std::abs(timeVal);

    enum FmtEntry {
        MS, SECS, MINS, HOURS, DAYS
    };

    for (int e = MS; e <= DAYS; ++e) {
        int modulo = 0;
        int minLength = 0;
        std::string separator;
        switch (e) {
            case MS: modulo = 1000; separator = ""; minLength = 3; break;
            case SECS: modulo = 60; separator = "."; minLength = 2; break;
            case MINS: modulo = 60; separator = ":"; minLength = 2; break;
            case HOURS: modulo = 24; separator = ":"; minLength = 2; break;
            case DAYS: modulo = 0; separator = ":"; minLength = 1; break;
        }

        int modVal = modulo == 0 ? modifiedTime : (modifiedTime % modulo);
        modifiedTime = modulo == 0 ? 0 : (modifiedTime / modulo);

        minLength -= boost::lexical_cast<std::string>(modVal).length();
        std::string zeroPadding;

        if (minLength > 0) {
            zeroPadding = std::string(minLength, '0');
        }

        formattedTime = zeroPadding + boost::lexical_cast<std::string>(modVal) + separator + formattedTime;
    }

    if (timeVal < 0) {
        formattedTime = "-" + formattedTime;
    }

    return formattedTime;
}

WebInterface::Impl::Impl() :
    m_handlerRegistration(boost::make_shared<HandlerRegistration>()) {
    using namespace boost::filesystem;

    (*m_handlerRegistration)
        (HandlerRegistration::Handler(
            uris::root::uri,
            &WebInterface::Impl::handleMain,
            "A web user interface for creating, destroying and manipulating ABR sessions"))
        (HandlerRegistration::Handler(
            uris::root::control::create_session::uri,
            &WebInterface::Impl::handleCreateSession,
            "Create a new ABR session for download or playback of a single asset.",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "A unique identifier for the new session")
                (uris::root::control::create_session::parameters::ptsBurstAdaptationMs, "The amount of additional content in milliseconds to burst at the start of playback.")
                (uris::root::control::create_session::parameters::delayStartMs, "The number of milliseconds in advance to announce ECM change before presentation of the associated content.")
                (uris::root::control::create_session::parameters::reviewBufferExpirationNoticeMs, "The number of milliseconds to notify of expiry of the review buffer availability in milliseconds.")
                (uris::root::control::create_session::parameters::maximumMemoryPoolSize, "The maximum size of data to hold in the ABR buffer in bytes.")
                (uris::root::control::create_session::parameters::maxDeliveryPerHandleData, "The maximum number of bytes to provide in any single data delivery.")
                (uris::root::control::create_session::parameters::blockSizeMax, "The maximum number of bytes of data to provide during CA decryption.")
                (uris::root::control::create_session::parameters::blockSizeMin, "The minimum number of bytes of data to provide during CA decryption.")
                (uris::root::control::create_session::parameters::blockSizeStep, "The step size of the data delivered for CA decryption.")
                (uris::root::control::create_session::parameters::blockAddressAlignment, "The block address alignment.")))
        (HandlerRegistration::Handler(
            uris::root::control::destroy_session::uri,
            &WebInterface::Impl::handleDestroySession,
            "Destroy an existing ABR session.",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session to destroy")))
        (HandlerRegistration::Handler(
            uris::root::query::list_sessions::uri,
            &WebInterface::Impl::handleListSessions,
            "List all ABR sessions currently instantiated."))
        (HandlerRegistration::Handler(
            uris::root::query::log::uri,
            &WebInterface::Impl::handleGetLog,
            "Provides log data using server push."))
        (HandlerRegistration::Handler(
            uris::root::query::statistics::uri,
            &WebInterface::Impl::handleGetStatistics,
            "Provides statistics update using server push.",
            boost::assign::map_list_of<std::string, std::string>
                (uris::root::query::statistics::parameters::serial, "The serial number of the last statistics update")))
        (HandlerRegistration::Handler(
        uris::root::control::set_output::uri,
            &WebInterface::Impl::handleSetOutput,
            "Sets the output destination of an ABR session.",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session to rewind")
                (uris::root::control::set_output::parameters::output, "The output destination (empty, filename, udp://, ves://)")))
        (HandlerRegistration::Handler(
            uris::root::control::rewind::uri,
            &WebInterface::Impl::handleRewind,
            "Request rewind on an ABR session.",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session to rewind")))
        (HandlerRegistration::Handler(
            uris::root::control::pause::uri,
            &WebInterface::Impl::handlePause,
            "Pause playback of an ABR session.",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session to pause")))
        (HandlerRegistration::Handler(
            uris::root::control::stop::uri,
            &WebInterface::Impl::handleStop,
            "Stop playback of an ABR session.",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session to stop")))
        (HandlerRegistration::Handler(
            uris::root::control::play::uri,
            &WebInterface::Impl::handlePlay,
            "Begin playback of an ABR session.",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session to begin playback")
                (uris::root::control::stop::uri, "The URI of the asset to play back.")))
        (HandlerRegistration::Handler(
            uris::root::control::fast_forward::uri,
            &WebInterface::Impl::handleFastForward,
            "Request fast forward of an ABR session.",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session to rewind")))
        (HandlerRegistration::Handler(
            uris::root::control::direct_api::set_source_uri::uri,
            &WebInterface::Impl::handleDirectApiAbrSetSourceURI,
            "Maps directly to ABR API AbrSetSourceURI",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session")
                (uris::root::control::direct_api::set_source_uri::parameters::uri, "The URI of the asset to set for playback.")
                (uris::root::control::direct_api::set_source_uri::parameters::seekPosition, "The seek position in milliseconds to use for the tune point")
                (uris::root::control::direct_api::set_source_uri::parameters::seekMode, "The seek anchor point to interpret the seek position from")))
        (HandlerRegistration::Handler(
            uris::root::control::direct_api::set_next_source_uri::uri,
            &WebInterface::Impl::handleDirectApiAbrSetNextSourceURI,
            "Maps directly to ABR API AbrSetNextSourceUri",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session")
                (uris::root::control::direct_api::set_next_source_uri::parameters::uri, "The URI of the asset to set for playback.")
                (uris::root::control::direct_api::set_next_source_uri::parameters::seekPosition, "The seek position in milliseconds to use for the tune point")
                (uris::root::control::direct_api::set_next_source_uri::parameters::seekMode, "The seek anchor point to interpret the seek position from")))
        (HandlerRegistration::Handler(
            uris::root::control::direct_api::start::uri,
            &WebInterface::Impl::handleDirectApiAbrStart,
            "Maps directly to ABR API AbrStart",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session")))
        (HandlerRegistration::Handler(
            uris::root::control::direct_api::stop::uri,
            &WebInterface::Impl::handleDirectApiAbrStop,
            "Maps directly to ABR API AbrStop",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session")
                (uris::root::control::direct_api::stop::parameters::stopMode, "The stop mode to request")))
        (HandlerRegistration::Handler(
            uris::root::control::direct_api::pause::uri,
            &WebInterface::Impl::handleDirectApiAbrPause,
            "Maps directly to ABR API AbrPause",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session")))
        (HandlerRegistration::Handler(
            uris::root::control::direct_api::resume::uri,
            &WebInterface::Impl::handleDirectApiAbrResume,
            "Maps directly to ABR API AbrResume",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session")))
        (HandlerRegistration::Handler(
            uris::root::control::direct_api::seek::uri,
            &WebInterface::Impl::handleDirectApiAbrSeek,
            "Maps directly to ABR API AbrSeek",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session")
                (uris::root::control::direct_api::seek::parameters::seekPosition, "The seek position in milliseconds to use for the tune point")
                (uris::root::control::direct_api::seek::parameters::seekMode, "The seek anchor point to interpret the seek position from")))
        (HandlerRegistration::Handler(
            uris::root::control::direct_api::trigger_subchannel_refresh::uri,
            &WebInterface::Impl::handleDirectApiAbrTriggerSubchannelRefresh,
            "Maps directly to ABR API AbrTriggerSubchannelRefresh",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session")))
        (HandlerRegistration::Handler(
            uris::root::control::direct_api::set_tune_time::uri,
            &WebInterface::Impl::handleDirectApiAbrSetTuneTime,
            "Maps directly to ABR API AbrSetTuneTime",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session")
                (uris::root::control::play::parameters::uri, "The URI of the content to playback.")))
        (HandlerRegistration::Handler(
            uris::root::control::direct_api::handle_decoder_underflow::uri,
            &WebInterface::Impl::handleDirectApiAbrHandleDecoderUnderflow,
            "Maps directly to ABR API AbrHandleDecoderUnderflow",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session")))
        (HandlerRegistration::Handler(
            uris::root::control::direct_api::notify_preprocessing_complete::uri,
            &WebInterface::Impl::handleDirectApiAbrNotifyPreProcessingComplete,
            "Maps directly to ABR API AbrNotifyPreprocessingComplete",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session")))
        (HandlerRegistration::Handler(
            uris::root::query::content::uri,
            &WebInterface::Impl::handleGetContent,
            "Stream the video received from an ABR session",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session")))
        (HandlerRegistration::Handler(
            uris::root::query::direct_api::get_current_position::uri,
            &WebInterface::Impl::handleDirectApiAbrGetCurrentPosition,
            "Maps directly to ABR API AbrGetCurrentPosition",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session")
                (uris::root::query::direct_api::get_current_position::parameters::positionMode, "The anchor to report the position relative to.")))
        (HandlerRegistration::Handler(
            uris::root::query::direct_api::get_last_seek_position::uri,
            &WebInterface::Impl::handleDirectApiAbrGetLastSeekPosition,
            "Maps directly to ABR API AbrGetLastSeekPosition",
            boost::assign::map_list_of<std::string, std::string>
                (uris::common::parameters::sessionName, "The unique identifier for the session")))
        (HandlerRegistration::Handler(
            uris::root::apidocs::uri,
            &WebInterface::Impl::handleApiDocRequest,
            "Show test application REST API documentation."));

    path webFilesPath(webFilesDir);

    recursive_directory_iterator endIter;

    for (recursive_directory_iterator dirIter(webFilesPath); dirIter != endIter; ++dirIter) {
        std::string filenameUri = uris::root::view::uri + dirIter->string().substr(std::string(webFilesDir).length() + 1);
        (*m_handlerRegistration)(filenameUri, &WebInterface::Impl::serveFile);
    }
}

WebInterface::Impl::~Impl() {
}

void WebInterface::Impl::operator()(
        pion::net::HTTPRequestPtr& request,
        pion::net::TCPConnectionPtr& tcp_conn) {

    // Get the request URI.
    const std::string &resource = request->getResource();

    // Find the request handler for this resource URI.

    HandlerRegistration::RequestHandlersMap::const_iterator i = m_handlerRegistration->getHandlersMap().find(resource);

    ResponseToRequestPtr response;

    try {
        // Invoke the request handler to generate the correct response.
        response = (this->*((i == m_handlerRegistration->getHandlersMap().end()) ? &Impl::handle404Request : i->second))(resource, request, tcp_conn);
    } catch (const QueryError &e) {
        // Most likely a parameter formatting error, return an error to the client.
        const XmlResponseDocumentPtr xmlResponse = boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
        xmlResponse->setResponse(XmlResponseDocument::RESPONSE_ERROR);
        xmlResponse->addAttribute(response::attributes::message, e.m_errorMessage);
        response = xmlResponse;
    }

    if (!response.get()) {
        XmlResponseDocumentPtr xmlResponse = boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
        xmlResponse->setResponse(XmlResponseDocument::RESPONSE_ERROR);
        xmlResponse->addAttribute(response::attributes::message, "An error occurred whilst processing the request.  No response was generated.");
    }
}

ResponseToRequestPtr WebInterface::Impl::handleApiDocRequest(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    XmlResponseDocumentPtr response = boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
    response->setResponse(XmlResponseDocument::RESPONSE_OK);

    const HandlerRegistration::HandlerApis &api = m_handlerRegistration->getApi();

    std::ostringstream xmlFragment;

    xmlFragment << "<" << response::apidocs::tag << ">\n";

    for (HandlerRegistration::HandlerApis::const_iterator i = api.begin(); i != api.end(); ++i) {
        xmlFragment 
            << "<" << response::apidocs::api::tag << " "
            << response::apidocs::api::attributes::uri << "='" << i->m_uri << "' "
            << response::apidocs::api::attributes::description << "='" << i->m_apiDescription << "'>\n";

        for (std::map<std::string, std::string>::const_iterator paramIter = i->m_mandatoryParams.begin(); paramIter != i->m_mandatoryParams.end(); ++paramIter) {
            xmlFragment
                << "<" << response::apidocs::api::param::tag << " "
                << response::apidocs::api::param::attributes::name << "='" << paramIter->first << "' "
                << response::apidocs::api::param::attributes::mandatory << "='yes' "
                << response::apidocs::api::param::attributes::description << "='" << paramIter->second << "' />\n";
        }

        for (std::map<std::string, std::string>::const_iterator paramIter = i->m_optionalParams.begin(); paramIter != i->m_optionalParams.end(); ++paramIter) {
            xmlFragment
                << "<" << response::apidocs::api::param::tag << " "
                << response::apidocs::api::param::attributes::name << "='" << paramIter->first << "' "
                << response::apidocs::api::param::attributes::mandatory << "='no' "
                << response::apidocs::api::param::attributes::description << "='" << paramIter->second << "' />\n";
        }

        xmlFragment
            << "</" << response::apidocs::api::tag << ">\n";
    }

    xmlFragment << "</" << response::apidocs::tag << ">\n";
    response->addPayloadXmlFragment(xmlFragment.str());

    return response;
}

ResponseToRequestPtr WebInterface::Impl::handleMain(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    return serveFile(uris::root::view::uri + "main.html", request, tcp_conn);
}

template<typename T>
void assertPopulatedAndAssign(pion::net::HTTPRequestPtr& request, const char *const paramName, T &v) {
    
    std::string paramValue = request->getQuery(paramName);

    if (paramValue.empty()) {
        throw QueryError(paramName, std::string(paramName) + " must contain a non-null value.");
    } else try {
        v = boost::lexical_cast<T>(paramValue);
    } catch (boost::bad_lexical_cast &) {
        throw QueryError(paramName, std::string(paramName) + " is formatted incorrectly.");
    }
}

ResponseToRequestPtr WebInterface::Impl::handleCreateSession(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    std::string sessionName;
    ABR_SESSION_CONFIG sessionConfig;
    char *zeroFill = reinterpret_cast<char*>(&sessionConfig);
    std::fill(zeroFill, zeroFill + sizeof(sessionConfig), 0);

    XmlResponseDocumentPtr response;

    assertPopulatedAndAssign(request, uris::common::parameters::sessionName, sessionName);
    assertPopulatedAndAssign(request, uris::root::control::create_session::parameters::ptsBurstAdaptationMs, sessionConfig._ptsBurstAdaptationMs);
    assertPopulatedAndAssign(request, uris::root::control::create_session::parameters::delayStartMs, sessionConfig._delayStartMs);
    assertPopulatedAndAssign(request, uris::root::control::create_session::parameters::reviewBufferExpirationNoticeMs, sessionConfig._reviewBufferExpirationNoticeMs);
    assertPopulatedAndAssign(request, uris::root::control::create_session::parameters::maximumMemoryPoolSize, sessionConfig._maximumMemoryPoolSize);
    assertPopulatedAndAssign(request, uris::root::control::create_session::parameters::maxDeliveryPerHandleData, sessionConfig._maxDeliveryPerHandleData);
    assertPopulatedAndAssign(request, uris::root::control::create_session::parameters::blockSizeMax, sessionConfig._decrypt._blockSizeMax);
    assertPopulatedAndAssign(request, uris::root::control::create_session::parameters::blockSizeMin, sessionConfig._decrypt._blockSizeMin);
    assertPopulatedAndAssign(request, uris::root::control::create_session::parameters::blockSizeStep, sessionConfig._decrypt._blockSizeStep);
    assertPopulatedAndAssign(request, uris::root::control::create_session::parameters::blockAddressAlignment, sessionConfig._decrypt._blockAddressAlignment);

    if (AbrSessionFactory::instance().createSession(sessionName, sessionConfig, AbrSessionFactory::DECRYPT_ASYNCHRONOUS)) {
        response = boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
        response->setResponse(XmlResponseDocument::RESPONSE_OK);
        // Send back session list.
        addSessionListXml(response);
    } else {
        // Duplicate session name, return an error to the client.
        response = boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
        response->setResponse(XmlResponseDocument::RESPONSE_ERROR);
        response->addAttribute(response::attributes::message, "A session using this name already exists.  Please specify a unique name.");

    }

    return response;
}

ResponseToRequestPtr WebInterface::Impl::handleDestroySession(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    std::string sessionName;

    XmlResponseDocumentPtr response;

    assertPopulatedAndAssign(request, uris::common::parameters::sessionName, sessionName);
    AbrSessionFactory::instance().destroySession(sessionName);
    response = boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
    response->setResponse(XmlResponseDocument::RESPONSE_OK);
    addSessionListXml(response);

    return response;
}

ResponseToRequestPtr WebInterface::Impl::handleListSessions(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    XmlResponseDocumentPtr response = boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
    response->setResponse(XmlResponseDocument::RESPONSE_OK);
    addSessionListXml(response);
    return response;
}

struct LogWriter : LogOutputListener {
    LogWriter(const int minLogLevel, pion::net::HTTPResponseWriterPtr writer) : 
        m_data(boost::make_shared<Data>()) {
        m_data->m_minLogLevel = minLogLevel;
        m_data->m_writer = writer;
        m_data->m_logLevels =
            boost::assign::map_list_of<int, std::string>
                (ABR_LOG_ERROR, "Error")
                (ABR_LOG_WARNING, "Warning")
                (ABR_LOG_MILESTONE, "Milestone")
                (ABR_LOG_MESSAGE, "Message")
                (ABR_LOG_TRACE, "Trace");

        m_data->m_writer->supportsChunkedMessages(true);
        m_data->m_writer->getResponse().setContentType("text/html");
        m_data->m_writer->write("");
        m_data->m_writer->sendChunk(*this);
    }

    virtual ~LogWriter() {
    }

    virtual void handleLogEntry(const LogLine &logLine) {
        // Oddly, higher log levels have a lower associated value, so this inversion is correct.
        if (logLine.m_logLevel <= m_data->m_minLogLevel || 1 == logLine.m_priority) {
            boost::mutex::scoped_lock lock(m_data->m_linesMutex);
            m_data->m_linesToWrite.push_back(
                std::string(
                    "<div class='logline'>"
                    "<div class='lv'>" + m_data->m_logLevels[logLine.m_logLevel] + (ABR_LOG_PRIORITY_PRODUCTION == logLine.m_priority ? "-PROD" : "") + "</div>"
                    "<div class='lf'>[" + logLine.m_file + "</div>"
                    "<div class='ll'>: " + boost::lexical_cast<std::string>(logLine.m_line) + "]</div>"
                    "<div class='lev" + 
                    boost::lexical_cast<std::string>(logLine.m_logLevel) + (ABR_LOG_PRIORITY_PRODUCTION == logLine.m_priority ? "-PROD" : "")  + "'>" + logLine.m_logEntry + "</div></div>"));
            m_data->m_linesArrived.notify_one();
        }
    }

    void operator()(boost::system::error_code e, size_t s) {
        boost::mutex::scoped_lock lock(m_data->m_linesMutex);
        // Wait for some content.
        m_data->m_writer->clear();
        if (m_data->m_linesToWrite.empty()) {
            m_data->m_linesArrived.wait(lock);
        }
        m_data->m_writer->write(m_data->m_linesToWrite.front());
        m_data->m_linesToWrite.pop_front();
        m_data->m_writer->sendChunk(*this);

    }

    virtual int getMinLogLevel() const {
        return m_data->m_minLogLevel;
    }

    struct Data {
        int m_minLogLevel;
        pion::net::HTTPResponseWriterPtr m_writer;
        std::map<int, std::string> m_logLevels;
        std::list<std::string> m_linesToWrite;
        boost::mutex m_linesMutex;
        boost::condition_variable m_linesArrived;
    };
    boost::shared_ptr<Data> m_data;
};

ResponseToRequestPtr WebInterface::Impl::handleGetLog(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    pion::net::HTTPResponseWriterPtr writer(
        pion::net::HTTPResponseWriter::create(tcp_conn, *request, boost::bind(&pion::net::TCPConnection::finish, tcp_conn)));
    
    int minLogLevel = ABR_LOG_TRACE;
    assertPopulatedAndAssign(request, uris::root::query::log::parameters::minLogLevel, minLogLevel);

    AbrLogOutputter::instance().addClient(boost::make_shared<LogWriter>(minLogLevel, writer));
    return boost::make_shared<ResponseAlreadySent>();
}

struct SessionUpdatePublisher {

    SessionUpdatePublisher(const int serial, pion::net::HTTPResponseWriterPtr writer) : m_data(boost::make_shared<Data>()) {
        m_data->m_serial = serial;
        m_data->m_writer = writer;

        m_data->m_writer->supportsChunkedMessages(true);
        m_data->m_writer->getResponse().setContentType("text/xml");
        m_data->m_writer->write("");
        m_data->m_writer->sendChunk(*this);

        AbrSessionFactory::instance().attachSessionUpdateListener(m_data);
    }

    template<typename T>
    std::string getLabel(const T &map, const typename T::key_type &key) {
        const typename T::const_iterator i = map.find(key);
        return (i == map.end() ? std::string("Unknown") : i->second) + " (" + boost::lexical_cast<std::string>(key) + ")";
    }

    void operator()(boost::system::error_code e, size_t s) {
        boost::mutex::scoped_lock lock(m_data->m_mutex);

        if (m_data->m_mostRecentSerial == m_data->m_serial) {
            m_data->m_condition.wait(lock);
        }
        m_data->m_writer->clear();
        m_data->m_writer->write("<?xml version='1.0' encoding='UTF-8'?>\n");
        m_data->m_writer->write(std::string("<") + response::tag + " " + response::attributes::result + "='OK'>\n");

        AbrSessionFactory::AbrSessionStateCollection sessionData = AbrSessionFactory::instance().getSessionStates(m_data->m_mostRecentSerial);

        std::ostringstream xmlFragment;
        xmlFragment << "<" << response::session_details::tag << " " << response::session_details::attributes::serial << "='" << m_data->m_mostRecentSerial << "'>";

        static const std::map<ABR_ASSET_TYPE, std::string> assetTypeLabel = 
            boost::assign::map_list_of<ABR_ASSET_TYPE, std::string>
                (ABR_ASSET_TYPE_LIVE, "Live")
                (ABR_ASSET_TYPE_VOD, "VOD");

        static const std::map<ABR_STATUS, std::string> statusLabel =
            boost::assign::map_list_of<ABR_STATUS, std::string>
                (ABR_STATUS_NOT_A_PROBLEM, "OK")
                (ABR_STATUS_BANDWIDTH_TOO_LOW, "Bandwidth too low")
                (ABR_STATUS_BANDWIDTH_OK, "Bandwidth OK")
                (ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT, "Pointer download timeout")
                (ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION, "No connection")
                (ABR_STATUS_POINTER_NOT_FOUND, "Pointer not found")
                (ABR_STATUS_MALFORMED_URI, "Malformed URI")
                (ABR_STATUS_BUFFER_IS_EMPTY, "Buffer is empty")
                (ABR_STATUS_BUFFER_HAS_DATA, "Buffer has data")
                (ABR_STATUS_NO_SUITABLE_BITRATES_AVAILABLE, "No suitable bitrates available")
                (ABR_STATUS_CONTENT_NOT_DECRYPTED, "Content not decrypted")
                (ABR_STATUS_BANDWIDTH_STARVATION, "Bandwidth starvation")
                (ABR_STATUS_POINTER_FILE_CORRUPT, "Pointer file corrupt")
                (ABR_STATUS_DOWNLOAD_COMPLETE, "Download complete")
                (ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST, "Download unable to persist manifest")
                (ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT, "Manifest file corrupt")
                (ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_SEGMENT, "Download unable to persist segment")
                (ABR_STATUS_OBJECT_NOT_AVAILABLE, "Object not available")
                (ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE, "Download network not available");

        for (AbrSessionFactory::AbrSessionStateCollection::const_iterator i = sessionData.begin(); i != sessionData.end(); ++i) {
            
            xmlFragment
                << "<" << response::session_details::session_data::tag << " "
                << response::session_details::session_data::attributes::name << "='" << i->first << "' "
                << response::session_details::session_data::attributes::asset_type << "='" << static_cast<int>(i->second.m_assetInfo._assetType) << "' "
                << response::session_details::session_data::attributes::asset_type_formatted << "='" << getLabel(assetTypeLabel, reinterpret_cast<const ABR_ASSET_TYPE &>(i->second.m_assetInfo._assetType)) << "' "
                << response::session_details::session_data::attributes::asset_duration << "='" << i->second.m_assetInfo._assetDurationMs << "' "
                << response::session_details::session_data::attributes::asset_duration_formatted << "='" << formatTime(i->second.m_assetInfo._assetDurationMs) << "' "
                << response::session_details::session_data::attributes::last_status << "='" << i->second.m_currentStatus << "' "
                << response::session_details::session_data::attributes::last_status_formatted << "='" << getLabel(statusLabel, i->second.m_currentStatus) << "' "
                << response::session_details::session_data::attributes::buffer_level_bytes << "='" << i->second.m_statistics._bufferLevelBytes << "' "
                << response::session_details::session_data::attributes::buffer_duration << "='" << i->second.m_statistics._bufferDuration << "' "
                << response::session_details::session_data::attributes::observed_bitrate << "='" << i->second.m_statistics._observedBitrate << "' "
                << response::session_details::session_data::attributes::downloaded_chunk_no << "='" << i->second.m_statistics._downloadedChunkNo << "' "
                << response::session_details::session_data::attributes::decoder_chunk_no << "='" << i->second.m_statistics._decoderChunkNo << "' "
                << response::session_details::session_data::attributes::downloaded_chunk_size << "='" << i->second.m_statistics._downloadedChunkSize << "' "
                << response::session_details::session_data::attributes::decoder_chunk_size << "='" << i->second.m_statistics._decoderChunkSize << "' "
                << response::session_details::session_data::attributes::downloaded_chunk_bitrate << "='" << i->second.m_statistics._downloadedChunkBitrate << "' "
                << response::session_details::session_data::attributes::decoder_chunk_bitrate << "='" << i->second.m_statistics._decoderChunkBitrate << "' "
                << response::session_details::session_data::attributes::downloaded_chunk_observed_bitrate << "='" << i->second.m_statistics._downloadedChunkObservedBitrate << "' "
                << response::session_details::session_data::attributes::decoder_chunk_observed_bitrate << "='" << i->second.m_statistics._decoderChunkObservedBitrate << "'/>\n";
        }
        xmlFragment << "</" << response::session_details::tag << ">\n";

        m_data->m_writer->write(xmlFragment.str());
      
        m_data->m_writer->write("</response>\n");

        m_data->m_writer->sendFinalChunk();
    }

    struct Data : SessionUpdateListener {
        int m_serial;
        int m_mostRecentSerial;
        pion::net::HTTPResponseWriterPtr m_writer;
        boost::mutex m_mutex;
        boost::condition_variable m_condition;

        virtual int getSerial() const {
            return m_serial;
        }

        virtual void handleSessionUpdate() {
            boost::mutex::scoped_lock lock(m_mutex);
            ++m_mostRecentSerial;
            m_condition.notify_one();
        }

        virtual bool setMostRecentSerial(const int mostRecentSerial) {
            m_mostRecentSerial = mostRecentSerial;

            if (m_mostRecentSerial != m_serial) {
                handleSessionUpdate();
            }

            return m_mostRecentSerial == m_serial;
        }
    };

    boost::shared_ptr<Data> m_data;
};

ResponseToRequestPtr WebInterface::Impl::handleGetStatistics(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    pion::net::HTTPResponseWriterPtr writer(
        pion::net::HTTPResponseWriter::create(tcp_conn, *request, boost::bind(&pion::net::TCPConnection::finish, tcp_conn)));
    
    int serial = 0;
    assertPopulatedAndAssign(request, uris::root::query::statistics::parameters::serial, serial);

    boost::make_shared<SessionUpdatePublisher>(serial,  writer);

    return boost::make_shared<ResponseAlreadySent>();
}

struct HttpContentOutputWriter : HttpContentOutput {
    explicit HttpContentOutputWriter(pion::net::HTTPResponseWriterPtr &responseWriter) : 
        m_data(boost::make_shared<Data>()) {
        m_data->m_writer = responseWriter;
        m_data->m_writer->supportsChunkedMessages(true);
        m_data->m_writer->getResponse().setContentType("video/mp2t");
        m_data->m_writer->sendChunk(*this);
    }

    void handleData(const char *const data, const unsigned long dataLength) {
        boost::mutex::scoped_lock lock(m_data->m_contentMutex);
        const size_t contentSize = m_data->m_content.size();
        m_data->m_content.resize(contentSize + dataLength);
        std::copy(data, data + dataLength, &m_data->m_content[contentSize]);
        m_data->m_contentArrived.notify_one();
    }

    void operator()(boost::system::error_code e, size_t s) {
        boost::mutex::scoped_lock lock(m_data->m_contentMutex);
        if (m_data->m_content.empty()) {
            m_data->m_contentArrived.wait(lock);
        }
        m_data->m_writer->clear();
        m_data->m_writer->write(&m_data->m_content[0], m_data->m_content.size());
        m_data->m_content.clear();
        m_data->m_writer->sendChunk(*this);
    }

    struct Data {
        pion::net::HTTPResponseWriterPtr m_writer;
        boost::mutex m_contentMutex;
        boost::condition_variable m_contentArrived;
        std::vector<char> m_content;
    };
    boost::shared_ptr<Data> m_data;
};

struct AttachContentListener {
    explicit AttachContentListener(pion::net::HTTPResponseWriterPtr responseWriter) : m_responseWriter(responseWriter) {
    }

    void operator()(AbrSession &session) {
        session.addHttpOutput(boost::make_shared<HttpContentOutputWriter>(boost::ref(m_responseWriter)));
    }

    pion::net::HTTPResponseWriterPtr m_responseWriter;
};

ResponseToRequestPtr WebInterface::Impl::handleGetContent(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr &tcp_conn) {
    pion::net::HTTPResponseWriterPtr writer(
        pion::net::HTTPResponseWriter::create(tcp_conn, *request, boost::bind(&pion::net::TCPConnection::finish, tcp_conn)));
    
    std::string sessionName;
    assertPopulatedAndAssign(request, uris::common::parameters::sessionName, sessionName);

    AttachContentListener attachContentListener(writer);

    AbrSessionFactory::instance().apply(sessionName, attachContentListener);
    return boost::make_shared<ResponseAlreadySent>();
}

ResponseToRequestPtr WebInterface::Impl::handle404Request(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {

    ResponseToRequestPtr response;

    pion::net::HTTPResponseWriterPtr writer(
        pion::net::HTTPResponseWriter::create(tcp_conn, *request, boost::bind(&pion::net::TCPConnection::finish, tcp_conn)));
    writer->getResponse().setStatusCode(404);
    writer->write("<html><head><title>404 Not found</title></head><body>Could not handle request for document " + uri + " because there is no handler registered for this URI.</body></html>");
    writer->send();

    return response;
}

ResponseToRequestPtr WebInterface::Impl::serveFile(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr &tcp_conn) {
    using namespace boost::filesystem;
    using namespace pion::net;

    enum { MAX_CHUNK_SIZE = 4096 };

    ResponseToRequestPtr response(boost::make_shared<ResponseAlreadySent>());

    const std::string filename = uri.substr(uris::root::view::uri.length());

    if (
        request->getMethod() == HTTPTypes::REQUEST_METHOD_GET ||
        request->getMethod() == HTTPTypes::REQUEST_METHOD_POST ||
        request->getMethod() == HTTPTypes::REQUEST_METHOD_HEAD) {

        path filePath(path(webFilesDir) / filename);

        std::ifstream f;

        f.open(filePath.string().c_str(), std::ios_base::in | std::ios_base::binary | std::ios_base::beg);

        if (!f.fail()) {
            f.seekg(0, std::ios_base::end);
            int fileSizeRemaining = f.tellg();
            f.seekg(0, std::ios_base::beg);
            HTTPResponseWriterPtr writer(HTTPResponseWriter::create(tcp_conn, *request,
                             boost::bind(&TCPConnection::finish, tcp_conn)));
            writer->getResponse().setStatusCode(HTTPTypes::RESPONSE_CODE_OK);

            std::string::size_type extPos = uri.find_last_of('.');

            if (extPos != std::string::npos) {
                std::string ext = uri.substr(extPos + 1);
                std::map<std::string, std::string> contentTypeMap = 
                    boost::assign::map_list_of<std::string, std::string>
                        ("html", "text/html")
                        ("css", "text/css")
                        ("gif", "image/gif")
                        ("js", "text/javascript")
                        ("png", "image/png")
                        ("xsl", "text/xsl");

                if (contentTypeMap.find(ext) != contentTypeMap.end()) {
                    writer->getResponse().setContentType(contentTypeMap[ext]);
                }
            }

            std::vector<char> buf;
            buf.resize(MAX_CHUNK_SIZE);
            while (f.good() && !f.eof() && fileSizeRemaining) {
                using namespace std;
                const int readThisTime = min<int>(fileSizeRemaining, MAX_CHUNK_SIZE);
                f.read(&buf[0], readThisTime);

                writer->write(&buf[0], readThisTime);
                fileSizeRemaining -= readThisTime;
            }
            writer->send();
            
        } else {
            handle404Request(uri, request, tcp_conn);
        }
    } else {
        // HTTP request method not supported.
        static const std::string NOT_ALLOWED_HTML_START =
                "<html><head>\n"
                "<title>405 Method Not Allowed</title>\n"
                "</head><body>\n"
                "<h1>Not Allowed</h1>\n"
                "<p>The requested method ";
        static const std::string NOT_ALLOWED_HTML_FINISH =
            " is not allowed on this server.</p>\n"
            "</body></html>\n";
        HTTPResponseWriterPtr writer(HTTPResponseWriter::create(tcp_conn, *request,
                                     boost::bind(&TCPConnection::finish, tcp_conn)));
        writer->getResponse().setStatusCode(HTTPTypes::RESPONSE_CODE_METHOD_NOT_ALLOWED);
        writer->getResponse().setStatusMessage(HTTPTypes::RESPONSE_MESSAGE_METHOD_NOT_ALLOWED);
        writer->writeNoCopy(NOT_ALLOWED_HTML_START);
        writer << request->getMethod();
        writer->writeNoCopy(NOT_ALLOWED_HTML_FINISH);
        writer->getResponse().addHeader("Allow", "GET, HEAD");
        writer->send();
    }

    return response;
}

struct SetOutput {

    explicit SetOutput(const std::string &output) : m_output(output) {
    }

    void operator()(AbrSession &session) {
        session.setOutput(m_output);
    }

    const std::string m_output;
};

ResponseToRequestPtr WebInterface::Impl::handleSetOutput(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    std::string sessionName;
    assertPopulatedAndAssign(request, uris::common::parameters::sessionName, sessionName);
    std::string output = request->getQuery(uris::root::control::set_output::parameters::output);

    SetOutput setOutput(output);

    AbrSessionFactory::instance().apply(sessionName, setOutput);
    return boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
}

struct TrickSpeedControl {
    enum Control {
        CONTROL_FORWARD,
        CONTROL_BACKWARD
    };

    explicit TrickSpeedControl(const enum Control trickSpeedControl) : m_trickSpeedControl(trickSpeedControl) {
    }

    void operator()(AbrSession &session) {
        session.setResponseAutomation(true);
        session.modifyTrickSpeed(m_trickSpeedControl == CONTROL_FORWARD);
    }

    Control m_trickSpeedControl;
};

ResponseToRequestPtr WebInterface::Impl::handleRewind(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    std::string sessionName;
    assertPopulatedAndAssign(request, uris::common::parameters::sessionName, sessionName);
    std::string contentUri = request->getQuery(uris::root::control::play::parameters::uri);

    TrickSpeedControl trickSpeedControl(TrickSpeedControl::CONTROL_BACKWARD);
    AbrSessionFactory::instance().apply(sessionName, trickSpeedControl);

    return boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
}

struct PauseControl {
    void operator()(AbrSession &session) {
        session.setResponseAutomation(false);
        session.pauseResume();
    }
};

ResponseToRequestPtr WebInterface::Impl::handlePause(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    std::string sessionName;
    assertPopulatedAndAssign(request, uris::common::parameters::sessionName, sessionName);

    PauseControl pauseControl;

    AbrSessionFactory::instance().apply(sessionName, pauseControl);
    return boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
}

struct StopControl {
    void operator()(AbrSession &session) {
        session.setResponseAutomation(false);
        session.stop();
    }
};

ResponseToRequestPtr WebInterface::Impl::handleStop(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    std::string sessionName;
    assertPopulatedAndAssign(request, uris::common::parameters::sessionName, sessionName);

    StopControl stopControl;

    AbrSessionFactory::instance().apply(sessionName, stopControl);
    return boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
}

struct PlayControl {
    explicit PlayControl(const std::string &uri) : m_uri(uri) {
    }

    void operator()(AbrSession &session) {
        session.setResponseAutomation(true);
        session.play(m_uri);
    }

    const std::string m_uri;
};


ResponseToRequestPtr WebInterface::Impl::handlePlay(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    std::string sessionName;
    assertPopulatedAndAssign(request, uris::common::parameters::sessionName, sessionName);
    std::string contentUri = request->getQuery(uris::root::control::play::parameters::uri);

    PlayControl playControl(contentUri);

    AbrSessionFactory::instance().apply(sessionName, playControl);
    return boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
}

ResponseToRequestPtr WebInterface::Impl::handleFastForward(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    std::string sessionName;
    assertPopulatedAndAssign(request, uris::common::parameters::sessionName, sessionName);
    std::string contentUri = request->getQuery(uris::root::control::play::parameters::uri);

    TrickSpeedControl trickSpeedControl(TrickSpeedControl::CONTROL_FORWARD);
    AbrSessionFactory::instance().apply(sessionName, trickSpeedControl);

    return boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
}

struct DirectApiAbrSetSourceURI {
    DirectApiAbrSetSourceURI(const std::string &uri, int seekPosition, ABR_POSITION_TYPE positionMode) :
        m_uri(uri),
        m_seekPosition(seekPosition),
        m_positionMode(positionMode) {
    }

    void operator()(AbrSession &session) {
        session.setResponseAutomation(false);
        AbrSetSourceURI(session, m_uri.c_str(), m_seekPosition, m_positionMode);
    }

    const std::string m_uri;
    const int m_seekPosition;
    const ABR_POSITION_TYPE m_positionMode;
};

ResponseToRequestPtr WebInterface::Impl::handleDirectApiAbrSetSourceURI(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    std::string sessionName;
    assertPopulatedAndAssign(request, uris::common::parameters::sessionName, sessionName);
    std::string contentUri = request->getQuery(uris::root::control::direct_api::set_source_uri::parameters::uri);

    int seekPosition = 0;
    assertPopulatedAndAssign(request, uris::root::control::direct_api::set_source_uri::parameters::seekPosition, seekPosition);
    int positionMode = 0;
    assertPopulatedAndAssign(request, uris::root::control::direct_api::set_source_uri::parameters::seekMode, positionMode);

    
    DirectApiAbrSetSourceURI directApiCall(uri, seekPosition, static_cast<ABR_POSITION_TYPE>(positionMode));
    AbrSessionFactory::instance().apply(sessionName, directApiCall);

    return boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
}

struct DirectApiAbrSetNextSourceURI {
    DirectApiAbrSetNextSourceURI(const std::string &uri, int seekPosition, ABR_POSITION_TYPE positionMode) :
        m_uri(uri),
        m_seekPosition(seekPosition),
        m_positionMode(positionMode) {
    }

    void operator()(AbrSession &session) {
        session.setResponseAutomation(false);
        AbrSetNextSourceURI(session, m_uri.c_str(), m_seekPosition, m_positionMode);
    }

    const std::string m_uri;
    const int m_seekPosition;
    const ABR_POSITION_TYPE m_positionMode;
};

ResponseToRequestPtr WebInterface::Impl::handleDirectApiAbrSetNextSourceURI(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    std::string sessionName;
    assertPopulatedAndAssign(request, uris::common::parameters::sessionName, sessionName);
    std::string contentUri = request->getQuery(uris::root::control::direct_api::set_next_source_uri::parameters::uri);

    int seekPosition = 0;
    assertPopulatedAndAssign(request, uris::root::control::direct_api::set_next_source_uri::parameters::seekPosition, seekPosition);
    int positionMode = 0;
    assertPopulatedAndAssign(request, uris::root::control::direct_api::set_next_source_uri::parameters::seekMode, positionMode);

    
    DirectApiAbrSetNextSourceURI directApiCall(uri, seekPosition, static_cast<ABR_POSITION_TYPE>(positionMode));
    AbrSessionFactory::instance().apply(sessionName, directApiCall);

    return boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
}

struct DirectApiAbrStart {
    void operator()(AbrSession &session) {
        session.setResponseAutomation(false);
        AbrStart(session);
    }
};

ResponseToRequestPtr WebInterface::Impl::handleDirectApiAbrStart(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    std::string sessionName;
    assertPopulatedAndAssign(request, uris::common::parameters::sessionName, sessionName);
    
    DirectApiAbrStart directApiCall;
    AbrSessionFactory::instance().apply(sessionName, directApiCall);

    return boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
}

struct DirectApiAbrStop {
    DirectApiAbrStop(const int stopMode) : m_stopMode(stopMode) {
    }

    void operator()(AbrSession &session) {
        session.setResponseAutomation(false);
        AbrStop(session, m_stopMode);
    }

    const int m_stopMode;
};

ResponseToRequestPtr WebInterface::Impl::handleDirectApiAbrStop(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    std::string sessionName;
    assertPopulatedAndAssign(request, uris::common::parameters::sessionName, sessionName);
    
    int stopMode = 0;
    assertPopulatedAndAssign(request, uris::root::control::direct_api::stop::parameters::stopMode, stopMode);

    DirectApiAbrStop directApiCall(stopMode);
    AbrSessionFactory::instance().apply(sessionName, directApiCall);

    return boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
}

struct DirectApiAbrPause {

    void operator()(AbrSession &session) {
        session.setResponseAutomation(false);
        AbrPause(session);
    }
};

ResponseToRequestPtr WebInterface::Impl::handleDirectApiAbrPause(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    std::string sessionName;
    assertPopulatedAndAssign(request, uris::common::parameters::sessionName, sessionName);
    
    DirectApiAbrPause directApiCall;
    AbrSessionFactory::instance().apply(sessionName, directApiCall);

    return boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
}

struct DirectApiAbrResume {

    void operator()(AbrSession &session) {
        session.setResponseAutomation(false);
        AbrResume(session);
    }
};

ResponseToRequestPtr WebInterface::Impl::handleDirectApiAbrResume(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    std::string sessionName;
    assertPopulatedAndAssign(request, uris::common::parameters::sessionName, sessionName);
    
    DirectApiAbrResume directApiCall;
    AbrSessionFactory::instance().apply(sessionName, directApiCall);

    return boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
}

struct DirectApiAbrSeek {
    DirectApiAbrSeek(int seekPosition, ABR_POSITION_TYPE positionMode) :
        m_seekPosition(seekPosition),
        m_positionMode(positionMode) {
    }

    void operator()(AbrSession &session) {
        AbrSeek(session, m_seekPosition, m_positionMode);
    }

    const int m_seekPosition;
    const ABR_POSITION_TYPE m_positionMode;
};

ResponseToRequestPtr WebInterface::Impl::handleDirectApiAbrSeek(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    std::string sessionName;
    assertPopulatedAndAssign(request, uris::common::parameters::sessionName, sessionName);

    int seekPosition = 0;
    assertPopulatedAndAssign(request, uris::root::control::direct_api::seek::parameters::seekPosition, seekPosition);
    int positionMode = 0;
    assertPopulatedAndAssign(request, uris::root::control::direct_api::seek::parameters::seekMode, positionMode);

    DirectApiAbrSeek directApiCall(seekPosition, static_cast<ABR_POSITION_TYPE>(positionMode));
    AbrSessionFactory::instance().apply(sessionName, directApiCall);

    return boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
}

struct DirectApiAbrGetCurrentPosition {
    explicit DirectApiAbrGetCurrentPosition(XmlResponseDocumentPtr response, ABR_POSITION_TYPE positionMode) :
        m_response(response),
        m_positionMode(positionMode) {
    }

    void operator()(AbrSession &session) {
        int position = AbrGetCurrentPosition(session, m_positionMode);

        std::ostringstream xmlFragment;

        xmlFragment
            << "<sessiondata sessionid='" << session.getSessionName() << "'>"
            << "<"
            << response::current_position::tag 
            << " "
            << response::current_position::attributes::value
            << "='" << position << "' "
            << response::current_position::attributes::formatted
            << "='"
            << formatTime(position)
            << "' />"
            << "</sessiondata>";
        
        m_response->addPayloadXmlFragment(xmlFragment.str());
    }

    XmlResponseDocumentPtr m_response;
    const ABR_POSITION_TYPE m_positionMode;
};

ResponseToRequestPtr WebInterface::Impl::handleDirectApiAbrGetCurrentPosition(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    std::string sessionName;
    assertPopulatedAndAssign(request, uris::common::parameters::sessionName, sessionName);

    int positionMode = 0;
    assertPopulatedAndAssign(request, uris::root::query::direct_api::get_current_position::parameters::positionMode, positionMode);

    XmlResponseDocumentPtr response = boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
    DirectApiAbrGetCurrentPosition directApiCall(response, static_cast<ABR_POSITION_TYPE>(positionMode));
    AbrSessionFactory::instance().apply(sessionName, directApiCall);

    return response;
}

struct DirectApiAbrGetLastSeekPosition {

    void operator()(AbrSession &session) {
        AbrGetLastSeekPosition(session, 0);
    }
};

ResponseToRequestPtr WebInterface::Impl::handleDirectApiAbrGetLastSeekPosition(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    std::string sessionName;
    assertPopulatedAndAssign(request, uris::common::parameters::sessionName, sessionName);
    
    DirectApiAbrGetLastSeekPosition directApiCall;
    AbrSessionFactory::instance().apply(sessionName, directApiCall);

    return boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
}

struct DirectApiAbrTriggerSubchannelRefresh {

    void operator()(AbrSession &session) {
        AbrTriggerSubchannelRefresh(session);
    }
};

ResponseToRequestPtr WebInterface::Impl::handleDirectApiAbrTriggerSubchannelRefresh(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    std::string sessionName;
    assertPopulatedAndAssign(request, uris::common::parameters::sessionName, sessionName);
    
    DirectApiAbrTriggerSubchannelRefresh directApiCall;
    AbrSessionFactory::instance().apply(sessionName, directApiCall);

    return boost::make_shared<XmlResponseDocument>(boost::ref(request), boost::ref(tcp_conn));
}

ResponseToRequestPtr WebInterface::Impl::handleDirectApiAbrSetTuneTime(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    return ResponseToRequestPtr();
}

ResponseToRequestPtr WebInterface::Impl::handleDirectApiAbrHandleDecoderUnderflow(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    return ResponseToRequestPtr();
}

ResponseToRequestPtr WebInterface::Impl::handleDirectApiAbrNotifyPreProcessingComplete(const std::string &uri, pion::net::HTTPRequestPtr& request, pion::net::TCPConnectionPtr& tcp_conn) {
    return ResponseToRequestPtr();
}

void WebInterface::Impl::addSessionListXml(XmlResponseDocumentPtr &response) {
    AbrSessionFactory::AbrSessionDetailsCollection sessionDetails = AbrSessionFactory::instance().getSessionDetails();

    std::ostringstream xmlFragment;

    xmlFragment << "<" << response::sessionlist::tag << ">\n";

    for (AbrSessionFactory::AbrSessionDetailsCollection::const_iterator i = sessionDetails.begin(); i != sessionDetails.end(); ++i) {
        xmlFragment << "<" << response::sessionlist::session::tag << " " << response::sessionlist::session::attributes::name << "='" << i->m_sessionName << "' />\n";
    }

    xmlFragment << "</" << response::sessionlist::tag << ">\n";

    response->addPayloadXmlFragment(xmlFragment.str());
}

#endif // TESTER_ENABLE_WEB_INTERFACE
