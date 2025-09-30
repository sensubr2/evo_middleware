/*****************************************************************************
*  Copyright (c) 2014  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems, without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Qt WebKit Browser
*  Task/Module Name    :  JSPA
*  File Name           :  EvoFileSystemUtils.h
*  Author              :  Jose Lejin P J
*
*  Description         :  JSPA interface utility for FileSystem
*
******************************************************************************/
#ifndef __EVOFILESYSTEMUTILS_H__
#define __EVOFILESYSTEMUTILS_H__

#include <QString>
#include <QVariantMap>
#include <QDir>
#include <QList>
#include <QPair>

namespace FileType {
    enum {
        FOLDER   = 1,
        FILE     = 2,
    };
}

class EvoFileSystemPayload
{
public:
    EvoFileSystemPayload(const unsigned int& srcAppHandle, const QString& filePath,
                     const size_t& fileStartIndex, const size_t& cnt,
                     const QString& reqId);
    virtual ~EvoFileSystemPayload();

    unsigned int soureAppHandle() const { return m_soureAppHandle; }
    QString path() const { return m_path; }
    size_t startIndex() const { return m_startIndex; }    
    size_t count() const { return m_count; }    
    QString requestId() const { return m_requestId; }
    
    static EvoFileSystemPayload* initializeFileSystemPayload(const unsigned int& soureAppHandle, const QVariantMap& options);   

private:
    unsigned int m_soureAppHandle;
    QString m_path;  
    size_t m_startIndex;
    size_t m_count;        
    QString m_requestId;
};

class EvoFileSystemUtils
{
public:
    EvoFileSystemUtils();
    virtual ~EvoFileSystemUtils();

    bool isValidPath(const QString& path);
    void getFileInfoList(const QString& path, QFileInfoList& fileList);

private:
    QPair<QString, QFileInfoList> getCacheEntry(const QString& path);
    void printCache();
    void clearCache();
    unsigned int getCacheLimit();
    
    QDir m_dir;
    QList<QPair<QString, QFileInfoList> > m_cache;
};

#endif // __EVOFILESYSTEMUTILS_H__
