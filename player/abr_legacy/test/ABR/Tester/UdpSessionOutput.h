#ifndef UDPSESSIONOUTPUT_H
#define UDPSESSIONOUTPUT_H

#ifdef TESTER_ENABLE_WEB_INTERFACE

#include "SessionOutput.h"
#include "udpsender.h"

#include <boost/cstdint.hpp>

/**
 * Output content to a UDP socket.
 */
class UdpSessionOutput : public SessionOutput {
public:
    /**
     * Initialise output to the given destination address and port.
     * @param dest UDP destination address.
     * @param port UDP destination port.
     */
    UdpSessionOutput(const char *const dest, const boost::uint16_t port);

    /**
     * Close the UDP socket.
     */
    virtual ~UdpSessionOutput();

    /**
     * Send some data to the socket.
     * @param ts The data to send.
     * @param tsLength The number of dytes of data to send.
     */
    virtual void handleData(const char* const ts, const unsigned long tsLength);

private:
    /// The output UDP socket.
    UDP_SENDER_INFO m_udpSocket;
};

#endif // TESTER_ENABLE_WEB_INTERFACE

#endif

