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
*  File Name           :  EvoInjectable.h
*  Author              :  Saravanan KR
*
*  Description         :  Provides infrastructure for other modules to inject
*                         javascript code and objects to webframe
*
******************************************************************************/
#ifndef __EVOINJECTABLE_H__
#define __EVOINJECTABLE_H__

#include <QObject>
#include <QString>
#include <QStringList>
#include <QList>
#include <QPair>

class QWebFrame;

class EvoInjectable : public QObject
{
    Q_OBJECT

public:
    Q_INVOKABLE EvoInjectable();
    Q_INVOKABLE EvoInjectable(const EvoInjectable& injectable);
    Q_INVOKABLE EvoInjectable(const QStringList& jsFileList);
    virtual ~EvoInjectable();

    void inject(QWebFrame *frameInstance);
    QWebFrame* webFrame();

private:
    void injectJsContent(const QString& jsFileName);

private:
    QWebFrame* m_frame;

protected:
    QStringList m_jsSrcList;
    QList<QPair <QString, QObject*> > m_jsObjList;
};

#endif /* __EVOINJECTABLE_H__ */
