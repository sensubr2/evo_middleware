#ifndef QDBUSCONNECTION_H
#define QDBUSCONNECTION_H

#include <QString>
#include <QObject>

/**
 * @brief Mock implementation of QDBusConnection for unit testing
 * 
 * This mock provides the essential interface needed by TransientSignalStatusNotifierImpl
 * without requiring actual D-Bus infrastructure. It simulates the behavior of:
 * - sessionBus() static method
 * - registerObject() method
 * - registerService() method
 * 
 * The mock tracks registration calls for verification in tests.
 */
class QDBusConnection
{
public:
    /**
     * @brief Mock constructor
     */
    QDBusConnection() = default;
    
    /**
     * @brief Mock destructor
     */
    ~QDBusConnection() = default;

    /**
     * @brief Mock implementation of QDBusConnection::sessionBus()
     * @return Reference to a mock session bus connection
     * 
     * Returns a static instance that simulates the D-Bus session bus.
     * This allows the TransientSignalStatusNotifierImpl to obtain a connection
     * without requiring actual D-Bus infrastructure.
     */
    static QDBusConnection& sessionBus();

    /**
     * @brief Mock implementation of registerObject()
     * @param path The D-Bus object path
     * @param object The QObject to register
     * @return true to simulate successful registration
     * 
     * Simulates registering an object on the D-Bus. In the real implementation,
     * this would expose the object's methods and signals over D-Bus.
     * The mock version records the call for test verification.
     */
    bool registerObject(const QString& path, QObject* object);

    /**
     * @brief Mock implementation of registerService()
     * @param serviceName The D-Bus service name to register
     * @return true to simulate successful registration
     * 
     * Simulates registering a service name on the D-Bus. In the real implementation,
     * this would make the service available to other D-Bus clients.
     * The mock version records the call for test verification.
     */
    bool registerService(const QString& serviceName);

    // Test verification methods
    /**
     * @brief Get the last registered object path for testing
     * @return The path used in the last registerObject() call
     */
    static QString getLastObjectPath();

    /**
     * @brief Get the last registered object for testing
     * @return Pointer to the object used in the last registerObject() call
     */
    static QObject* getLastRegisteredObject();

    /**
     * @brief Get the last registered service name for testing
     * @return The service name used in the last registerService() call
     */
    static QString getLastServiceName();

    /**
     * @brief Reset mock state for clean testing
     * 
     * Clears all recorded registration calls to ensure tests start
     * with a clean state.
     */
    static void resetMockState();

private:
    // Static mock state for tracking calls
    static QString s_lastObjectPath;
    static QObject* s_lastRegisteredObject;
    static QString s_lastServiceName;
    static QDBusConnection s_sessionBusInstance;
};

#endif // QDBUSCONNECTION_H