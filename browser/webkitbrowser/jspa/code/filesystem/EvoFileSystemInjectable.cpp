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
*  File Name           :  EvoFileSystemInjectable.cpp
*  Author              :  Jose Lejin P J
*
*  Description         :  JSPA interface for FileSystem
*
******************************************************************************/
#include <QString>
#include <QtCore/QMetaType>
#ifdef ENABLE_QT5
#include <QtWebKitWidgets/QWebFrame>
#else
#include <QtWebKit/QWebFrame>
#endif /* ENABLE_QT5 */
#include <QtCore/QMetaType>

#include "wkdebug.h"
#include "webpage.h"
#include "browserapplication.h"
#include "EvoJspaCommon.h"
#include "EvoFileSystemInjectable.h"

#define WK_DBG(x) WK_JSPA_FILESYSTEM_DBG(x)

#define COUNT               "count"
#define TYPE                "type"
#define NAME                "name"

static inline unsigned int currentAppHandle(QWebFrame* webframe)
{
    return (static_cast<WebPage*>(webframe->page())->appHandle());
}

EvoFileSystemInjectable::EvoFileSystemInjectable(const EvoFileSystemInjectable& fileSystemInjectable)
    : EvoInjectable(fileSystemInjectable)
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

EvoFileSystemInjectable::EvoFileSystemInjectable()
    : EvoInjectable(QStringList() << QLatin1String("/NDS_EXT/filesystem.js"))
{
    WK_ENTRY_DBG();

    m_jsObjList.append(QPair<QString, QObject*>(QLatin1String("__cisco_FileSystem__"), this));
    WK_DBG(("EvoFileSystemInjectable object created"));

    // Connect Signal Slots
    connect(this, SIGNAL(sigGetFileCountImpl(const EvoFileSystemPayload*)), this,
            SLOT(slotGetFileCountImpl(const EvoFileSystemPayload*)), Qt::QueuedConnection);
    connect(this, SIGNAL(sigGetFilesImpl(const EvoFileSystemPayload*)), this,
            SLOT(slotGetFilesImpl(const EvoFileSystemPayload*)), Qt::QueuedConnection);       

    // Build constants for error JSON object
    m_errorJson[(Error::name[Error::INFORMATION_UNAVAILABLE])] = Error::INFORMATION_UNAVAILABLE;
    m_errorJson[(Error::name[Error::INVALID_VALUE ])] = Error::INVALID_VALUE;
    m_errorJson[(Error::name[Error::READ_ONLY ])] = Error::READ_ONLY;    
    m_errorJson[(Error::name[Error::TIMEOUT ])] = Error::TIMEOUT;    
    
    WK_EXIT_DBG();
}

EvoFileSystemInjectable::~EvoFileSystemInjectable()
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

void EvoFileSystemInjectable::getFileCount(const QVariantMap& options)
{
    WK_ENTRY_DBG();
    
    EvoFileSystemPayload* fileSystemPayload = EvoFileSystemPayload::initializeFileSystemPayload(currentAppHandle(webFrame()), options);
    if(fileSystemPayload) {
        sigGetFileCountImpl(fileSystemPayload); 
    } else {
        WK_DBG(("fileSystemPayload is  NULL."));  
    }    
    
    WK_EXIT_DBG();
}

void EvoFileSystemInjectable::getFiles(const QVariantMap& options)
{
    WK_ENTRY_DBG();

    EvoFileSystemPayload* fileSystemPayload = EvoFileSystemPayload::initializeFileSystemPayload(currentAppHandle(webFrame()), options);
    if(fileSystemPayload) {    
        sigGetFilesImpl(fileSystemPayload);    
    } else {
        WK_DBG(("fileSystemPayload is  NULL."));  
    }           
    
    WK_EXIT_DBG();
}

void EvoFileSystemInjectable::slotGetFileCountImpl(const EvoFileSystemPayload* fileSystemPayload)
{
    Error::code errCode = Error::NONE;
    QString path;
    QFileInfoList fileList;

    WK_ENTRY_DBG();  
    
    if(fileSystemPayload) {
        path = fileSystemPayload->path();
        WK_DBG(("path[%s]", path.toUtf8().constData()));

        if(path.isEmpty()) {
            errCode = Error::INVALID_VALUE;    
        } else {
            if(m_utils.isValidPath(path)) {
                m_utils.getFileInfoList(path, fileList);
            } else {
                errCode = Error::INVALID_VALUE;            
            }
        }
    } else {
        WK_DBG(("fileSystemPayload is  NULL."));    
        errCode = Error::INFORMATION_UNAVAILABLE;      
    }  
        
    if(errCode != Error::NONE) {
        // Update error JSON object with CODE
        m_errorJson[QLatin1String(CODE)] = errCode;
        // Invoke JS with JSON
        sigErrorJson(fileSystemPayload->requestId(), m_errorJson);        
    } else {
        QVariantMap successJson; 
        // Build result JSON object
        successJson[QLatin1String(COUNT)] = fileList.count();
        // Invoke JS with JSON
        sigSuccessJson(fileSystemPayload->requestId(), successJson);
    }

    if(fileSystemPayload) {
        delete fileSystemPayload;    
    }
    
    WK_EXIT_DBG();
}

void EvoFileSystemInjectable::slotGetFilesImpl(const EvoFileSystemPayload* fileSystemPayload)
{
    Error::code errCode = Error::NONE;
    QString path;    
    size_t startIndex = 0;    
    size_t count = 0;
    QFileInfoList fileList;
    
    WK_ENTRY_DBG();  
    
    if(fileSystemPayload) {  
        path = fileSystemPayload->path();    
        startIndex = fileSystemPayload->startIndex();    
        count = fileSystemPayload->count(); 
        WK_DBG(("path[%s] startIndex[%d] count[%d]", path.toUtf8().constData(), startIndex, count));

        if(path.isEmpty() || startIndex < 0 || count <= 0) {
            errCode = Error::INVALID_VALUE;    
        } else {
            if(m_utils.isValidPath(path)) {
                m_utils.getFileInfoList(path, fileList);
                size_t fileListAvailableCount = fileList.count();
                if(startIndex >= fileListAvailableCount) {
                    errCode = Error::INVALID_VALUE;
                } else {
                    fileListAvailableCount = fileListAvailableCount - startIndex; // Reset to only available from startIndex
                    if(fileListAvailableCount < count) {
                        count = fileListAvailableCount; // Reset to only available
                    } 
                }            
            } else {
                errCode = Error::INVALID_VALUE;            
            }
        }        
    } else {
        WK_DBG(("fileSystemPayload is  NULL."));    
        errCode = Error::INFORMATION_UNAVAILABLE;      
    }  
    
    if(errCode != Error::NONE) {
        // Update error JSON object with CODE
        m_errorJson[QLatin1String(CODE)] = errCode;
        // Invoke JS with JSON
        sigErrorJson(fileSystemPayload->requestId(), m_errorJson);    
    } else {
        QVariantList successJsonArray;
        // Build result JSON object array
        for (int i = startIndex; i < (startIndex+count); ++i) {
            QFileInfo fileInfo = fileList.at(i);
            QVariantMap jsonObject;
            
            if(fileInfo.isDir()) {
                jsonObject[QLatin1String(TYPE)] = FileType::FOLDER;
            } else if(fileInfo.isFile()) {
                jsonObject[QLatin1String(TYPE)] = FileType::FILE;         
            }
            else {
                WK_DBG(("Unknown type fileInfo. Ignored.")); 
                continue;
            }
            jsonObject[QLatin1String(NAME)] = fileInfo.fileName();
            
            successJsonArray << jsonObject;
        }        
        
        // Invoke JS with JSON array
        sigSuccessJsonArray(fileSystemPayload->requestId(), successJsonArray);
    }

    if(fileSystemPayload) {
        delete fileSystemPayload;    
    }
    
    WK_EXIT_DBG();
}
    
#include "moc_EvoFileSystemInjectable.cpp"
