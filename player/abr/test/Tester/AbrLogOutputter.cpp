#ifdef TESTER_ENABLE_WEB_INTERFACE

#include "AbrLogOutputter.h"

#include "ABR.h"

AbrLogOutputter::AbrLogOutputter() {
    AbrSetLogger(&AbrLogOutputter::logHandler);
}

AbrLogOutputter::~AbrLogOutputter() {
}

AbrLogOutputter &AbrLogOutputter::instance() {
    static AbrLogOutputter singleton;
    return singleton;
}

void AbrLogOutputter::logHandler(const char *file, const int line, const int logLevel, const char *logEntry) {
    int level = ::AbrLoggerExtractLogLevel(logLevel);
    int priority = ::AbrLoggerExtractPriority(logLevel);

    instance().handleLog(file, line, level, priority, logEntry);
}

void AbrLogOutputter::addClient(LogOutputListenerPtr writer) {
    boost::mutex::scoped_lock bigFatLock(m_bigFatMutex);
    m_clients.push_back(writer);
    for (LogLineCollection::const_iterator i = m_logEntries.begin(); i != m_logEntries.end(); ++i) {
        writer->handleLogEntry(*i);
    }
}

void AbrLogOutputter::handleLog(const char *file, const int line, const int logLevel, const int priority, const char *logEntry) {
    LogLine logLine(file, line, logLevel, logEntry);
    boost::mutex::scoped_lock bigFatLock(m_bigFatMutex);
    m_logEntries.push_back(logLine);
    for (LogListenerCollection::iterator i = m_clients.begin(); i != m_clients.end(); ++i) {
        (*i)->handleLogEntry(logLine);
    }
}

#endif
