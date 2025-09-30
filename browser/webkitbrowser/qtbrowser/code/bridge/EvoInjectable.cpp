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
*  File Name           :  EvoInjectable.cpp
*  Author              :  Saravanan KR
*
*  Description         :  Provides infrastructure for other modules to inject
*                         javascript code and objects to webframe
*
******************************************************************************/

#ifdef ENABLE_QT5
#include <QtWebKitWidgets/QWebFrame>
#else
#include <QtWebKit/QWebFrame>
#endif /* ENABLE_QT5 */
#include <QList>

#include "wkcommon.h"
#include "wkmemory.h"
#include "wkdebug.h"

#include "EvoUtils.h"

#include "EvoInjectable.h"

#define WK_DBG(x) WK_INJECTABLE_DBG(x)

EvoInjectable::EvoInjectable()
    : QObject(0)
    , m_frame(0)
{
}

EvoInjectable::EvoInjectable(const EvoInjectable& injectable)
    : QObject(injectable.parent())
    , m_frame(injectable.m_frame)
    , m_jsSrcList(injectable.m_jsSrcList)
    , m_jsObjList(injectable.m_jsObjList)
{

}

EvoInjectable::EvoInjectable(const QStringList& jsFileList)
    : m_jsSrcList(jsFileList)
{

}

EvoInjectable::~EvoInjectable()
{

}

void EvoInjectable::inject(QWebFrame *frameInstance) {
    m_frame = frameInstance;

    if (m_frame) {
        // Inject JS Source Code
        const int listSize = m_jsSrcList.size();
        for (int idx = 0; idx < listSize; ++idx) {
            injectJsContent(m_jsSrcList.at(idx));
        }

        // Add C++ Objects to JS Window Object
        // NOTE: The object will never be explicitly deleted by QtWebKit
        // Care should be take to the injected objects
        const int objListSize = m_jsObjList.size();
        for (int idx = 0; idx < objListSize; ++idx) {
            const QPair<QString, QObject*>& pairObj = m_jsObjList.at(idx);
            m_frame->addToJavaScriptWindowObject(pairObj.first, pairObj.second);
        }
    } else {
        WK_ERROR_DBG(("m_frame pointer is invalid"));
    }
}

void EvoInjectable::injectJsContent(const QString& jsFileName) {
    int jsContentSize = 0;
    if (EvoUtils::getFileSize(jsFileName.toUtf8().data(), jsContentSize)) {
        char* jsContentBuffer = static_cast<char*>(WKMEMORY_Malloc(jsContentSize));
        if (jsContentBuffer) {
            if (EvoUtils::readFile(jsFileName.toUtf8().data(), jsContentBuffer, jsContentSize)) {
                QString jsString = QString::fromLatin1(jsContentBuffer, jsContentSize);
                m_frame->evaluateJavaScript(jsString);
            } else {
                WK_ERROR_DBG(("Unable to read script file[%s]", jsFileName.toUtf8().data()));
            }
            WKMEMORY_Free(jsContentBuffer);
        } else {
            WK_ERROR_DBG(("Unable allocate memory for script file[%s]"
                " of size[%d]", jsFileName.toUtf8().data(), jsContentSize));
        }
    } else {
        WK_ERROR_DBG(("Unable to open file [%s]", jsFileName.toUtf8().data()));
    }
}

QWebFrame* EvoInjectable::webFrame() {
    return m_frame;
}

#include "moc_EvoInjectable.cpp"

