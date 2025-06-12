#ifndef HANDLERREGISTRATION_H
#define HANDLERREGISTRATION_H

#ifdef TESTER_ENABLE_WEB_INTERFACE

#include "WebInterfaceImpl.h"

#include <map>
#include <string>

namespace uris {
    namespace common {
        namespace parameters {
            const char *const sessionName = "sessionname";
        }
    }
    namespace root {
        /// The root directory is the file served as the default UI.
        static const std::string uri("/");
        namespace apidocs {
            /// A uri to display API documentation for all REST APIs for the test application.
            static const std::string uri(root::uri + "apidocs");
        }
        namespace view {
            /// The view directory contains files used to display the user UI.
            static const std::string uri(root::uri + "view/");
        }
        namespace control {
            /// The control interface provides a REST API for creating, destroying and manipulating ABR sessions by name.
            static const std::string uri(root::uri + "control/");

            /// The create_session API maps to AbrCreateSession, allowing a session to be created and referenced by name.
            namespace create_session {
                static const std::string uri(control::uri + "create_session");
                namespace parameters {
                    const char *const ptsBurstAdaptationMs = "ptsburstadaptationms";
                    const char *const delayStartMs = "delaystartms";
                    const char *const reviewBufferExpirationNoticeMs = "reviewbufferexpirationnoticems";
                    const char *const maximumMemoryPoolSize = "maximummemorypoolsize";
                    const char *const maxDeliveryPerHandleData = "maxdeliveryperhandledata";
                    const char *const blockSizeMax = "blocksizemax";
                    const char *const blockSizeMin = "blocksizemin";
                    const char *const blockSizeStep = "blocksizestep";
                    const char *const blockAddressAlignment = "blockaddressalignment";
                }
            }

            /// The destroy_session API maps to AbrDestroySession, allowing a session to be destroyed by name.
            namespace destroy_session { static const std::string uri(control::uri + "destroy_session"); }

            /// The set_output API sets the session output location, can be empty/UDP/file/ES, etc.
            namespace set_output {
                static const std::string uri(control::uri + "set_output");
                namespace parameters {
                    const char *const output = "output";
                };
            }
            
            /// The rewind API maps to trick mode rewind.
            namespace rewind { static const std::string uri(control::uri + "rewind"); }
            
            /// The pause API maps to AbrPause.
            namespace pause { static const std::string uri(control::uri + "pause"); }
            
            /// The stop API stops download and playback of a currently playing asset.
            namespace stop { static const std::string uri(control::uri + "stop"); }
            
            /// The play API begins playback of an ABR session.
            namespace play {
                static const std::string uri(control::uri + "play");

                namespace parameters {
                    static const std::string uri = "url";
                }
            }
            
            /// The fast_forward API maps to trick mode fast forward.
            namespace fast_forward { static const std::string uri(control::uri + "fast_forward"); }

            namespace direct_api {
                /// The direct interface provides access to underlying ABR APIs for session control.
                static const std::string uri(control::uri + "direct/");
                namespace set_source_uri {
                    static const std::string uri(direct_api::uri + "set_source_uri");
                    
                    namespace parameters {
                        static const char *const uri = "uri";
                        static const char *const seekPosition = "seek_position";
                        static const char *const seekMode = "seek_mode";
                    }
                }

                namespace set_next_source_uri {
                    static const std::string uri(direct_api::uri + "set_next_source_uri");
                    namespace parameters {
                        static const char *const uri = "uri";
                        static const char *const seekPosition = "seek_position";
                        static const char *const seekMode = "seek_mode";
                    }
                }

                namespace start {
                    static const std::string uri(direct_api::uri + "start");
                }

                namespace stop {
                    static const std::string uri(direct_api::uri + "stop");
                    namespace parameters {
                        static const char *const stopMode = "stop_mode";
                    }
                }

                namespace pause {
                    static const std::string uri(direct_api::uri + "pause");
                }

                namespace resume {
                    static const std::string uri(direct_api::uri + "resume");
                }

                namespace seek {
                    static const std::string uri(direct_api::uri + "seek");
                    namespace parameters {
                        static const char *const seekPosition = "seek_position";
                        static const char *const seekMode = "seek_mode";
                    }
                }

                namespace trigger_subchannel_refresh { static const std::string uri(direct_api::uri + "trigger_subchannel_refresh"); }
                namespace set_tune_time { static const std::string uri(direct_api::uri + "set_tune_time"); }
                namespace handle_decoder_underflow { static const std::string uri(direct_api::uri + "handle_decoder_underflow"); }
                namespace notify_preprocessing_complete { static const std::string uri(direct_api::uri + "notify_preprocessing_complete"); }
            }
        };

        namespace query {
            /// The query interface provides an API for querying the current state of the tester and the sessions within it.
            static const std::string uri(root::uri + "query/");
            /// The list_sessions API call provides an API for querying the current list of sessions active in the tester.
            namespace list_sessions { static const std::string uri(query::uri + "list_sessions"); }
            /// The log API provides a server push API for retrieving ABR logs.
            namespace log {
                static const std::string uri(query::uri + "log");

                namespace parameters {
                    static const char *const minLogLevel = "min_log_level";
                }
            }

            namespace statistics {
                static const std::string uri(query::uri + "statistics");

                namespace parameters {
                    static const char *const serial = "serial";
                }
            }

            // The content API provides a server push for received video content for a session.
            namespace content {
                static const std::string uri(query::uri + "content");
            }

            namespace direct_api {
                /// The direct interface provides access to underlying ABR APIs for session control.
                static const std::string uri(query::uri + "direct/");

                namespace get_current_position {
                    static const std::string uri(direct_api::uri + "get_current_position");
                    namespace parameters {
                        static const char *const positionMode = "position_mode";
                    }
                }
                
                namespace get_last_seek_position {
                    static const std::string uri(direct_api::uri + "get_last_seek_position");
                }
            }
        }
    }
};

/**
 * Register a HTTP URI handler.
 */
class WebInterface::Impl::HandlerRegistration {
public:
    /**
     * Handler instance.
     */
    struct Handler {
        /// The URI fragment to handle.
        std::string m_uri;
        /// The handler function binder.
        WebInterface::Impl::HandleOperationMemFun m_handler;
        /// A description of the web API entry.
        std::string m_apiDescription;
        /// The parameters that are mandatory, and their associated descriptions.
        std::map<std::string, std::string> m_mandatoryParams;
        /// The parameters that are optional, and their associated descriptions.
        std::map<std::string, std::string> m_optionalParams;

        /**
         * Struct constructor which initialises each of the members.
         * @param uri Maps to m_uri.
         * @param handler Maps to m_handler.
         * @param apiDescription Maps to m_apiDescription.
         * @param mandatoryParams Maps to m_mandatoryParams.
         * @param optionalParams Maps to m_optionalParams.
         */
        Handler(
            const std::string &uri,
            WebInterface::Impl::HandleOperationMemFun handler,
            const std::string apiDescription,
            std::map<std::string, std::string> mandatoryParams = std::map<std::string, std::string>(),
            std::map<std::string, std::string> optionalParams = std::map<std::string, std::string>()) :
            m_uri(uri),
            m_handler(handler),
            m_apiDescription(apiDescription),
            m_mandatoryParams(mandatoryParams),
            m_optionalParams(optionalParams) {
        }
    };

    /**
     * Constructs the registration map.
     */
    HandlerRegistration();

    /// Typedef of handlers to functions.
    typedef std::map<std::string, WebInterface::Impl::HandleOperationMemFun> RequestHandlersMap;

    /// Typedef of vector of registered handler APIs.
    typedef std::vector<Handler> HandlerApis;

    /**
     * Returns the map of registered handlers.
     * @return Map of registered handlers.
     */
    const RequestHandlersMap &getHandlersMap();

    /**
     * Register the given handler.
     * @param handler The handler to register.
     * @return Reference to *this.
     */
    HandlerRegistration &operator()(Handler handler);
    /**
     * Register the given handler.
     * @param uri The uri of the handler.
     * @param handler The handler functor to map to the URI.
     * @return Reference to *this.
     */
    HandlerRegistration &operator()(const std::string &uri, WebInterface::Impl::HandleOperationMemFun handler);

    /**
     * Return the API definition.
     * @return The API definition.
     */
    const HandlerApis &getApi() const;
private:
    /// A map of registered handlers.
    RequestHandlersMap m_handlersMap;
    /// The HTTP API.
    HandlerApis m_api;
};

#endif // TESTER_ENABLE_WEB_INTERFACE

#endif

