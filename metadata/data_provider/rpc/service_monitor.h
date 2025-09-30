#ifndef __SERVICE_MONITOR_H__
#define __SERVICE_MONITOR_H__

// #include <mutex>
#include <atomic>
#include <functional>

#include "dbus_daemon.h"

#define SERVICE_STARTED "STARTED"
#define SERVICE_STOPPED "STOPPED"

typedef std::function<void (const std::string&, const std::string&)> StatusChangedCB;

class ServiceMonitor : public org::freedesktop::DBus_proxy, public DBus::ObjectProxy {
public:
    ServiceMonitor(DBus::Connection &connection) :
            ObjectProxy(connection, "/org/freedesktop/DBus", "org.freedesktop.DBus"),
            m_lock(false) {}

    void NameOwnerChanged(const std::string &serviceName, const std::string &oldOwner, const std::string &newOwner) override {

        // remove if changing to mutex
        if (!m_lock) {
            std::cout << "ServiceMonitor not enable yet ?" << std::endl;
            return;
        }

        // Note we receive this signal twice when service is created / terminated
        // Example:
        //              NameOwnerChanged serviceName [:1.289] oldOwner: [] newOwner: [:1.289]
        //              NameOwnerChanged serviceName [org.freedesktop.DBus.Examples.Echo] oldOwner: [] newOwner: [:1.289]
        // workaround if serviceName == newOwner, don't process
        if (serviceName == newOwner || serviceName == oldOwner)
            return;

//        std::cout << __FUNCTION__ << " serviceName [" << serviceName << "] oldOwner: [" << oldOwner << "] newOwner: ["
//             << newOwner << "]" << std::endl;

        StatusChangedCB cb = nullptr;
        {
            // lock_guard<mutex> lg(m_lock);
            auto it = m_servicesMonitored.find(serviceName);

            if (it == m_servicesMonitored.end())
                return;

            cb = it->second;
        }

        if (oldOwner.empty()) {
            // service started
            cb(serviceName, SERVICE_STARTED);
        } else if (newOwner.empty()) {
            // service stopped
            cb(serviceName, SERVICE_STOPPED);
        }

        std::cout << std::endl;
    }

    // currently only implemented as one time trigger
    // if concurrency is required change m_lock type to mutex
    void start() {
        m_lock = true;
    }

    void add_service(const std::string& service, StatusChangedCB cb){
        if (cb) {
            // lock_guard<mutex> lg(m_lock);
            m_servicesMonitored[service] = cb;
        }
    }

private:
    std::map<std::string, StatusChangedCB> m_servicesMonitored;
    // deliberately not using mutex as add_service will be called only during initialization
    // std::mutex m_lock;
    std::atomic<bool> m_lock;
};

#endif // __SERVICE_MONITOR_H__
