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
*  Task/Module Name    :  QT Browser Memory Info
*  File Name           :  EvoMemoryProfile.h
*  Author              :  Jose Lejin PJ
*
*  Description         :  This module exposes the Memory Info related methods to application via QT bridge.
*
******************************************************************************/

#ifndef _QEVOMEMORYPROFILE_H
#define _QEVOMEMORYPROFILE_H

#include <QObject>
#include <QVariantMap>

#include "EvoInjectable.h"

class EvoMemoryProfile : public EvoInjectable 
{
    Q_OBJECT

public:
    Q_INVOKABLE EvoMemoryProfile();
    virtual ~EvoMemoryProfile();    

    Q_INVOKABLE QVariantMap getMemoryInfo();
};

#endif // _QEVOMEMORYPROFILE_H
