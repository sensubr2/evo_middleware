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
*  File Name           :  EvoFileSystemInjectable.h
*  Author              :  Jose Lejin P J
*
*  Description         :  JSPA interface for FileSystem
*
******************************************************************************/
#ifndef _EVOFILESYSTEMINJECTABLE__
#define _EVOFILESYSTEMINJECTABLE__ 

#include <QVariantMap>
 
#include "EvoInjectable.h"
#include "EvoFileSystemUtils.h"
#include "EvoJspaCommon.h"

class EvoFileSystemInjectable : public EvoInjectable
{
    Q_OBJECT

public:
    Q_INVOKABLE EvoFileSystemInjectable();
    Q_INVOKABLE EvoFileSystemInjectable(const EvoFileSystemInjectable& fileSystemInjectable);
    virtual ~EvoFileSystemInjectable();

    Q_INVOKABLE void getFileCount(const QVariantMap& options = QVariantMap());
    Q_INVOKABLE void getFiles(const QVariantMap& options = QVariantMap());

    // Signals to JS
    Q_SIGNAL void sigErrorJson(QString reqId, QVariantMap errorJson); 
    Q_SIGNAL void sigSuccessJson(QString reqId, QVariantMap successJson);            
    Q_SIGNAL void sigSuccessJsonArray(QString reqId, QVariantList successJsonArray);                
    
private:
    // Signals
    Q_SIGNAL void sigGetFileCountImpl(const EvoFileSystemPayload*);
    Q_SIGNAL void sigGetFilesImpl(const EvoFileSystemPayload*); 
    
    // Slots
    Q_SLOT void slotGetFileCountImpl(const EvoFileSystemPayload*);
    Q_SLOT void slotGetFilesImpl(const EvoFileSystemPayload*); 
    
    QVariantMap m_errorJson;
    EvoFileSystemUtils m_utils;
};

#endif /* _EVOFILESYSTEMINJECTABLE__ */
