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
*  File Name           :  EvoCluster.cpp
*  Author              :  Saravanan KR
*
*  Description         :  Provides infrastructure for other modules to inject
*                         javascript code and objects to webframe
*
******************************************************************************/

#include <QObject>

#include "wkcommon.h"
#include "wkmemory.h"
#include "wkdebug.h"

#include "EvoInjectable.h"
#include "EvoCluster.h"
#include "EvoDefaultInjectList.h"
#include "EvoCustomInjectList.h"

#ifdef FEATURE_JSPA
#include "EvoJspa.h"
#endif

#define WK_DBG(x) WK_INJECTABLE_DBG(x)

void EvoCluster::init(void) {
    // Default injectable registration for meta types for all clusters
    EvoDefaultInjectList::init();
#ifdef FEATURE_JSPA
    // JSPA: Init will register the meta types of all clusters
    EvoJspa::init();
#endif
    // Project specific Javascript injetction
#ifdef WEBKIT_BROWSER_CUSTOM_INJECTIONS
    EvoCustomInjectList::init();
#endif  /* WEBKIT_BROWSER_CUSTOM_INJECTIONS */
}

EvoCluster::EvoCluster(QWebFrame *frame, QStringList clusterNames)
    : QObject(frame)
    , m_frame(frame)
{

    fillInjectableList(clusterNames);

    // Get ready to react if page changes including page load for the first time
    connect(m_frame, SIGNAL(javaScriptWindowObjectCleared()), this, SLOT(inject()));
}

EvoCluster::~EvoCluster()
{
    while(!m_injectableList.isEmpty()) {
        m_injectableList.takeFirst()->deleteLater();
    }
}

void EvoCluster::inject() {

    QString blankUrl=QString(QLatin1String("about:blank"));

    if( m_frame->url().toString().compare(blankUrl) != 0){
        WK_DBG(("m_injectableList.size()=> [%d]\n",m_injectableList.size()));
        for (int i = 0; i < m_injectableList.size(); i++) {
            m_injectableList.at(i)->inject(m_frame);
        }
        WK_DBG(("Content & Objects injected for url[%s]", m_frame->url().toString().toUtf8().constData()));
    } else {
        /*  Prevent the injection while exiting the browser session */
        WK_DBG(("Content & Objects are skipped for blank page url[%s]",m_frame->url().toString().toUtf8().constData()));
    }
}

void EvoCluster::fillInjectableList(const QStringList &clusterNames) {

    for (int idx = 0; idx < clusterNames.size(); idx++) {
        EvoInjectable *injectable = createInjectable(clusterNames.at(idx));

        if (injectable) {
            WK_DBG(("cluster[%s] injectable created", clusterNames.at(idx).toUtf8().constData()));
            m_injectableList << injectable;
        }
    }
}

EvoInjectable* EvoCluster::createInjectable(const QString& clusterName) {
    EvoInjectable *injectable = NULL;
    int type = QMetaType::type(clusterName.toUtf8().constData());
    if (type) {
#ifdef ENABLE_QT5
        QObject *object = static_cast<QObject*>(QMetaType::create(type));
#else
        QObject *object = static_cast<QObject*>(QMetaType::construct(type));
#endif /* ENABLE_QT5 */
        if (object) {
            QObject *instance = object->metaObject()->newInstance();
            if (instance) {
                injectable = qobject_cast<EvoInjectable*>(instance);
                if (!injectable) {
                    // the instance is NOT of type EvoInjectable
                    WK_ERROR_DBG(("Object is not of type EvoInjectable cluster[%s] "
                        "type[%d]", clusterName.toUtf8().constData(), type));
                    delete instance;
                }
            } else {
                // TODO: Clean-up?
                WK_ERROR_DBG(("Unable to instanciate for cluster[%s]",
                    clusterName.toUtf8().constData()));
            }
        } else {
            // TODO: Clean-up?
            WK_ERROR_DBG(("Unable to construct obj for cluster[%s]",
                clusterName.toUtf8().constData()));
        }
    } else {
        WK_ERROR_DBG(("Unable to find type for cluster[%s]",
            clusterName.toUtf8().constData()));
    }
    return injectable;
}

#include "moc_EvoCluster.cpp"

