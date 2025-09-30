/*****************************************************************************
*  Copyright (c) 2013  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QT Browser
*  Task/Module Name    :  QT Browser Device Handler
*  File Name           :  EvoDeviceEventHandler.h
*  Author              :  Murali Mohan
*
*  Description         :  Qt Browser Device Notification implementation.
*
******************************************************************************/
#ifndef _EVO_DEVICE_EVENT_HANDLER_H_
#define _EVO_DEVICE_EVENT_HANDLER_H_

#ifndef ENABLE_QT5
#include <QObject>
#endif /* !ENABLE_QT5 */
#include <QStringList>
#include <QString>
#include <QMap>

QT_BEGIN_HEADER
QT_BEGIN_NAMESPACE

class EvoDeviceEventHandler : public QObject
{
    Q_OBJECT
public:
    static EvoDeviceEventHandler& getInstance();
    int deviceNotification(ulong protocol, unsigned char* deviceName, ulong eventType);
    void loadPlugins();
    void unloadPlugins();

private:
    EvoDeviceEventHandler();
    virtual ~EvoDeviceEventHandler();
    /* Return list of Devices and plugins Name */
    QStringList getAvailablePluginsDeviceName() const;
    void loadOrUnloadPluginBasedOnParam(QString pluginParam, ulong deviceActionType);

    // Signals
    Q_SIGNAL void sigPostDeviceNotification(ulong protocol, QString deviceName, ulong eventType);
    // Slots
    Q_SLOT void slotReceiveDeviceNotification(ulong protocol, QString deviceName, ulong eventType);
    QMap<ulong, QObject*> m_pluginMapObjects;
};

QT_END_NAMESPACE
QT_END_HEADER

#endif /* _EVO_DEVICE_EVENT_HANDLER_H_ */

