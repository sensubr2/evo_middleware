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
*  File Name           :  EvoMainThread.cpp
*  Author              :  jagadeeswarar
*
*  Description         :  Contains functions which help in thread context switch
*
******************************************************************************/

#include <QtCore/QMetaType>
#include "EvoMainThread.h"

QT_BEGIN_NAMESPACE

void EvoMainThread::initialize()
{
    qRegisterMetaType<EvoMainThreadCallback>("EvoMainThreadCallback");
    EvoMainThread::sharedInstance();
}

EvoMainThread& EvoMainThread::sharedInstance()
{
    static EvoMainThread& sharedObject = *new EvoMainThread();
    return sharedObject;
}


void EvoMainThread::call(EvoMainThreadCallback callback, void* data)
{
    callback(data);
}

QT_END_NAMESPACE

#include "moc_EvoMainThread.cpp"

