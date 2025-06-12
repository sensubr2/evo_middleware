#ifndef SESSIONOUTPUT_H
#define SESSIONOUTPUT_H

#ifdef TESTER_ENABLE_WEB_INTERFACE

#include <boost/noncopyable.hpp>

/**
 * Interface for handle content output of a session.
 */
class SessionOutput : private boost::noncopyable {
public:
    /**
     * Virtual destructor for interface.
     */
    virtual ~SessionOutput();

    /**
     * Handle some data.
     * @param ts The data pointer.
     * @param tsLength The data length.
     */
    virtual void handleData(const char* const ts, const unsigned long tsLength) = 0;
};

#endif // TESTER_ENABLE_WEB_INTERFACE

#endif
