#ifdef TESTER_ENABLE_WEB_INTERFACE

#include "HandlerRegistration.h"

WebInterface::Impl::HandlerRegistration::HandlerRegistration() {
}

const WebInterface::Impl::HandlerRegistration::RequestHandlersMap &WebInterface::Impl::HandlerRegistration::getHandlersMap() {
    return m_handlersMap;
}

WebInterface::Impl::HandlerRegistration &WebInterface::Impl::HandlerRegistration::operator()(Handler handler) {
    m_api.push_back(handler);
    return (*this)(handler.m_uri, handler.m_handler);
}

WebInterface::Impl::HandlerRegistration &WebInterface::Impl::HandlerRegistration::operator()(const std::string &uri, WebInterface::Impl::HandleOperationMemFun handler) {
    m_handlersMap[uri] = handler;
    return *this;
}

const WebInterface::Impl::HandlerRegistration::HandlerApis &WebInterface::Impl::HandlerRegistration::getApi() const {
    return m_api;
}

#endif // TESTER_ENABLE_WEB_INTERFACE
