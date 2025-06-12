#ifndef ABRLOGOUTPUTTER_H
#define ABRLOGOUTPUTTER_H

#ifdef TESTER_ENABLE_WEB_INTERFACE

#include <list>
#include <string>
#include <vector>

#include <boost/shared_ptr.hpp>
#include <boost/thread/mutex.hpp>


/**
 * A struct to store the details of a log line.
 */
struct LogLine {
    /**
     * Initialise members of log line representation.
     * @param file The file name.
     * @param line The line number.
     * @param logLevel The log level.
     * @param logEntry The log entry text.
     */
    LogLine(const char *file, const int line, const int logLevel, const int priority, const char *logEntry) :
        m_file(file), m_line(line), m_logLevel(logLevel), m_priority(priority), m_logEntry(logEntry) {
    }

    /// The file name.
    std::string m_file;
    /// The line number.
    int m_line;
    /// The log level.
    const int m_logLevel;
    /// The log priority (default 0 or production 1)
    const int priority
    /// The log entry text.
    std::string m_logEntry;
};

/**
 * An interface for a log output listener.
 */
struct LogOutputListener {
    virtual ~LogOutputListener() {}
    virtual void handleLogEntry(const LogLine &) = 0;
    virtual int getMinLogLevel() const = 0;
};

/// Typedef for log output listener.
typedef boost::shared_ptr<LogOutputListener> LogOutputListenerPtr;

/**
 * Singleton for distributing output of all log data.
 */
class AbrLogOutputter {
public:
    /**
     * Return singleton instance.
     * @return Singleton instance.
     */
    static AbrLogOutputter &instance();

    /**
     * Handle a new log entry arrival.
     * Passes call onto singleton instance of handler.
     * @param file The filename.
     * @param line The log line.
     * @param logLevel The log level.
     * @param logEntry The log entry text.
     */
    static void logHandler(const char *file, const int line, const int logLevel, const char *logEntry);

    /**
     * Add a new client listener.
     * All existing log data will be sent to the listener on registration.
     * @param writer The client to output the log information to.
     */
    void addClient(LogOutputListenerPtr writer);
private:
    /**
     * Private singleton constructor.
     */
    AbrLogOutputter();
    /**
     * Private singleton destructor.
     */
    ~AbrLogOutputter();
    /**
     * Non-static handler a new log entry arrival.
     * @param file The filename.
     * @param line The log line.
     * @param logLevel The log level.
     * @param logEntry The log entry text.
     */
    void handleLog(const char *file, const int line, const int logLevel, const char *logEntry);
    /// Member mutex.
    boost::mutex m_bigFatMutex;
    /// A typedef for the listeners.
    typedef std::vector<LogOutputListenerPtr> LogListenerCollection;
    /// The registered clients.
    LogListenerCollection m_clients;
    /// A typedef for the log line collection.
    typedef std::list<LogLine> LogLineCollection;
    /// The log entries.
    LogLineCollection m_logEntries;
};

#endif // ifdef TESTER_ENABLE_WEB_INTERFACE

#endif

