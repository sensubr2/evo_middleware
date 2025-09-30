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
*  File Name           :  EvoCustomInjectList.h
*  Author              :  Vimalesh S
*
*  Description         :  Provides infrastructure for project specific JS to inject
*                         javascript code for the application use by defualt.
*                         The feature is enabled under WEBKIT_BROWSER_CUSTOM_INJECTIONS
*                         feature diversity flag. Refer wkcfg.h for more info
*
******************************************************************************/
#ifndef __EVOCUSTOMINJECTLIST_H__
#define __EVOCUSTOMINJECTLIST_H__

#include "EvoInjectable.h"
#include "wkcfg.h"

#ifdef WEBKIT_BROWSER_CUSTOM_INJECTIONS

class EvoCustomInjectList
{
public:
    static void init();
};


class EvoCustomInjectable : public EvoInjectable
{
    Q_OBJECT

public:
    Q_INVOKABLE EvoCustomInjectable();
    Q_INVOKABLE EvoCustomInjectable(const EvoCustomInjectable& other);
    virtual ~EvoCustomInjectable() {};
};

#endif /* WEBKIT_BROWSER_CUSTOM_INJECTIONS */

#endif /* __EVOCUSTOMINJECTLIST_H__ */

