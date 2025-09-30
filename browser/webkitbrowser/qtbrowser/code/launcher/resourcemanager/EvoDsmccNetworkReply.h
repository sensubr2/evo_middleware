/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  WK Browser
*  Task/Module Name    :  WK DSMCC/DVB
*  File Name           :  EvoDsmccNetworkReply.h
*  Author              :  jagadeeswarar
*
*  Description         :  used for DSMCC/DVB operations
*
******************************************************************************/


#ifndef _QNDSNETWORKREPLYDSMCCIMPL_H
#define _QNDSNETWORKREPLYDSMCCIMPL_H


#include "qnetworkreply.h"
#include "qnetworkaccessmanager.h"
#include <QFile>
#include "EvoFile.h"

QT_BEGIN_NAMESPACE

class EvoDsmccNetworkReply: public QNetworkReply
{
    Q_OBJECT
public:
    EvoDsmccNetworkReply(QObject *dsmccHandlerParent, const QNetworkRequest &req, const QNetworkAccessManager::Operation op);
    ~EvoDsmccNetworkReply();
    virtual void abort();
    // reimplemented from QNetworkReply
    virtual void close();
    virtual qint64 bytesAvailable() const;
    virtual bool isSequential () const;
    qint64 size() const;
    virtual qint64 readData(char *data, qint64 maxlen);
    static void notifyObjectAcquired(void* data, WKFILE_STATUS status);
private:
    WKFILE_HANDLE m_fileHandle;
};

QT_END_NAMESPACE

#endif // _QNDSNETWORKREPLYDSMCCIMPL_H
