#ifndef WEBINTERFACE_H
#define WEBINTERFACE_H

#ifdef TESTER_ENABLE_WEB_INTERFACE

#include <memory>

/**
 * Web interface class with implementation hidden.
 */
class WebInterface {
public:
    /**
     * Construct the web interface (and its private implementation).
     */
    WebInterface();

    /**
     * Destroy the web interface (and its private implementation).
     */
    virtual ~WebInterface();

    /**
     * Bind the web interface to the given port.
     */
    void run(const unsigned int port);
private:
    /// Private implementation class.
    class Impl;

    /// Pointer to private implementation.
    std::auto_ptr<Impl> m_impl;
};

#endif // TESTER_ENABLE_WEB_INTERFACE

#endif

