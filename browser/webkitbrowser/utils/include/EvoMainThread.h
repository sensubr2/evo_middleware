/*****************************************************************************
*  Copyright(c) 2013  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  Webkit Browser Utils
*  File Name           :  EvoMainThread.h
*  Author              :  jagadeeswarar
*
*  Description         :  Contains functions which help in thread context switch
*
******************************************************************************/

#ifndef _EVOMAINTHREAD_H
#define _EVOMAINTHREAD_H

#include <QObject>
#include "EvoUtils.h"

QT_BEGIN_NAMESPACE

class EvoMainThread : public QObject 
{
    Q_OBJECT

public:
    static void initialize();
    static EvoMainThread& sharedInstance();

    Q_INVOKABLE void  call(EvoMainThreadCallback callback, void* data);
};

QT_END_NAMESPACE

#endif // _EVOMAINTHREAD_H

