#ifndef SESSIONUPDATELISTENER_H
#define SESSIONUPDATELISTENER_H

#include <boost/shared_ptr.hpp>

class SessionUpdateListener {
public:
    /**
     * Virtual destructor for base classes.
     */
    virtual ~SessionUpdateListener();

    /**
     * Handle notification of a session update.
     */
    virtual void handleSessionUpdate() = 0;

    /**
     * Required by the interface, but not used for this instance.
     * @param mostRecentSerial Not used.
     * @return True if the serial number is the same as the current serial.
     */
    virtual bool setMostRecentSerial(const int mostRecentSerial) = 0;
};

/// Typedef for shared pointer to session update listener.
typedef boost::shared_ptr<SessionUpdateListener> SessionUpdateListenerPtr;

#endif
