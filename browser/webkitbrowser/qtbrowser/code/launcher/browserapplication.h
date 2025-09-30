/*****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QT Browser
*  Task/Module Name    :  QT Browser Launcher
*  File Name           :  Browserapplication.h
*  Author              :
*
*  Description         : QT Browser Application Launcher
*
******************************************************************************/
#ifndef __BROWSERAPPLICATION_H__
#define __BROWSERAPPLICATION_H__

#include <QApplication>
#include <QKeyEvent>
#ifdef ENABLE_QT5
#include <QtWidgets/qwidget.h>
#else
#include <QtGui/qwidget.h>
#endif /* ENABLE_QT5 */
#include <QUrl>
#include <QTimer>
#include <QList>
#include <QHash>

#include "EvoViewManager.h"

QT_BEGIN_NAMESPACE

class BrowserApplication : public QApplication
{
    Q_OBJECT

public:
    static BrowserApplication* getInstance();
    EvoViewManager* viewManager();

    int init(void);
    int stop(unsigned int);
    int start(char *launchUrl, unsigned int);
    int show(unsigned int);
    int hide(unsigned int);
    void restart();
    void updateAliveStatus();
    void allowUpdateRequest();    
    void disallowUpdateRequest();
    
private:
    BrowserApplication(int &argCount, char **argList);
    ~BrowserApplication();
    void applyGlobalSettings();

    bool notify(QObject *receiver, QEvent *event); // Over-riden method.
    
    // Signals
    Q_SIGNAL void sigPostStopEvent(unsigned int);
    Q_SIGNAL void sigPostStartEvent(const QUrl&, unsigned int);
    Q_SIGNAL void sigPostShowEvent(unsigned int);
    Q_SIGNAL void sigPostHideEvent(unsigned int);
    Q_SIGNAL void sigUpdateAliveStatus(void);    
    
    // Slots
    Q_INVOKABLE void restartImpl();
    Q_SLOT void slotReceiveStopEvent(unsigned int);
    Q_SLOT void slotReceiveStartEvent(const QUrl&, unsigned int);
    Q_SLOT void slotReceiveShowEvent(unsigned int);
    Q_SLOT void slotReceiveHideEvent(unsigned int);
    Q_SLOT void slotUpdateAliveStatus(void);        
    Q_SLOT void updateRequestTimeout();
    Q_SLOT void receiverDestroyed(QObject*);

    EvoViewManager* m_viewMgr;
    bool m_isBrowserAlive;
           
    // Cache the value to avoid function call.
    bool m_isTimerBasedRepaint;
    QTimer m_updateRequestTimer;
    // To maintain the update request order.
    QList<QObject*> m_receivers;
    // To maintain unique QObjects which requests updateEvent.
    // Here we need a HashSet, but Qt provides only HashMap. Inorder to achieve
    // HashSet keep both key & value same.
    QHash<QObject*, QObject*> m_receiversMap;
    bool m_allowUpdateRequest;    
};

QT_END_NAMESPACE

#endif /* __BROWSERAPPLICATION_H__ */
