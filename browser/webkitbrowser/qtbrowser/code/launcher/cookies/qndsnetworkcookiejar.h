/*****************************************************************************
*  Copyright (c) 2014  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QT Browser
*  Task/Module Name    :  Cookies
*  File Name           :  qndsnetworkcookiejar.h
*  Author              :  prashanth
*
*  Description         : sets and saves cookies(persistent) to disk
*
******************************************************************************/
#ifndef _QNDSNETWORKCOOKIEJAR_H_
#define _QNDSNETWORKCOOKIEJAR_H_

#include <QFile>
#include <QNetworkCookie>
#include <QNetworkCookieJar>
#include <QTimer>
#include <QMap>


class QNDSNetworkCookieJar : public QNetworkCookieJar {
    Q_OBJECT

public:
    QNDSNetworkCookieJar(QObject* derivedParent = 0);
    virtual ~QNDSNetworkCookieJar();

    bool setCookiesFromUrl(const QList<QNetworkCookie>&, const QUrl&);
    QList<QNetworkCookie> cookiesForUrl(const QUrl &url) const;

    void setDiskStorageEnabled(bool);
    void printAllCookies();
#ifdef ENABLE_DMSCD_TEMP_FIX
    void deleteDMSessionCookies();
#endif

private:
    Q_SLOT void saveToDisk();
    void extractRawCookies();
    void* readCookieFile(int* cookieBufferLen);
    void loadCookieMap(QList<QNetworkCookie> cookies);
    void scheduleSaveToDisk();
    void loadFromDisk();
    void reset();

private:
    QMap<QString, QList<QNetworkCookie> > m_cookieMap;
    QMap<QString, int > m_cookiePersistCount;
    QList<QByteArray> m_rawCookies;
    bool m_storageEnabled;
    bool m_autoSaveEnabled;
    QFile m_file;
    QTimer *m_timer;
};

#endif /* _QNDSNETWORKCOOKIEJAR_H_ */
