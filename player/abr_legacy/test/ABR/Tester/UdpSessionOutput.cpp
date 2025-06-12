#ifdef TESTER_ENABLE_WEB_INTERFACE

#include "UdpSessionOutput.h"

UdpSessionOutput::UdpSessionOutput(const char *const dest, const boost::uint16_t port) : m_udpSocket(setupSocket(dest, port)) {
}

UdpSessionOutput::~UdpSessionOutput() {
    destroySocket(m_udpSocket);
}

void UdpSessionOutput::handleData(const char* const ts, const unsigned long tsLength) {
    dumpTSOverSocket(m_udpSocket, ts, tsLength);
}

#endif // TESTER_ENABLE_WEB_INTERFACE