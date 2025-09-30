/*****************************************************************************
*  Copyright (c) 2014  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QT Browser
*  Task/Module Name    :  JSPA
*  File Name           :  EvoJspa.h
*  Author              :  Saravanan KR
*
*  Description         :  Injects the JSPA related scripts & objects to webframe
*
******************************************************************************/
#ifndef __EVOJSPA_H__
#define __EVOJSPA_H__

#include <QObject>

#include "EvoInjectable.h"

#define JSPA_CLUSTER_AMP        "AMPCluster"
#define JSPA_CLUSTER_SYSTEM     "SystemCluster"
#define JSPA_CLUSTER_APPMGR     "AppmgrCluster"
#define JSPA_CLUSTER_FILESYSTEM "FileSystemCluster"

class EvoJspa : public QObject
{
    Q_OBJECT

public:
    static void init();
    static EvoInjectable* createInjectableInstance(const QString& clusterName);
};

#endif /* __EVOJSPA_H__ */
