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
*  Task/Module Name    :  QT Browser Script Injection
*  File Name           :  EvoCluster.h
*  Author              :  Saravanan KR
*
*  Description         :  Provides infrastructure for other modules to inject
*                         javascript code and objects to webframe
*
******************************************************************************/
#ifndef __EVOCLUSTER_H__
#define __EVOCLUSTER_H__

#include <QObject>

#ifdef ENABLE_QT5
#include <QtWebKitWidgets/QWebFrame>
#else
#include <QtWebKit/QWebFrame>
#endif /* ENABLE_QT5 */
#include <QStringList>
#include <QString>
#include <QList>

#ifdef FEATURE_JSPA
#include "EvoJspa.h"
#endif

#define CLUSTER_NAME_IME            "ImeCluster"
#define CLUSTER_NAME_PLUGIN         "PluginCluster"
#define CLUSTER_NAME_FORM_CONTROL   "FormCluster"
#define CLUSTER_NAME_MEMORY_PROFILE "MemoryProfileCluster"

#define CLUSTER_NAME_CUSTOM_INJECTION   "CustomInjectionCluster"

class EvoInjectable;

class EvoCluster : public QObject
{
    Q_OBJECT

public:
    EvoCluster(QWebFrame *frame, QStringList clusterNames);
    virtual ~EvoCluster();
    static void init(void);

public slots:
    void inject();

private:
    void fillInjectableList(const QStringList &clusterNames);
    EvoInjectable* createInjectable(const QString& clusterName);

private:
    QWebFrame *m_frame;
    QList<EvoInjectable*> m_injectableList;
};

#endif // __EVOCLUSTER_H__
