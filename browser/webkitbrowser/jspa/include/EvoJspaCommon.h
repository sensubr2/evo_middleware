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
*  File Name           :  EvoJspaCommon.h
*  Author              :  Jose Lejin P J
*
*  Description         :  JSPA common defines
*
******************************************************************************/
#ifndef __EVOJSPACOMMON_H__
#define __EVOJSPACOMMON_H__

#include <QString>

#define CODE        "code"

namespace Error {
    enum code {
        NONE = 0,
        INFORMATION_UNAVAILABLE = 1,
        INVALID_VALUE = 2,
        READ_ONLY = 3,
        TIMEOUT = 4
    };
    
    const QString name[] = {QLatin1String("NONE"), 
                            QLatin1String("INFORMATION_UNAVAILABLE"),
                            QLatin1String("INVALID_VALUE"),
                            QLatin1String("READ_ONLY"),
                            QLatin1String("TIMEOUT")};
}

#endif /* __EVOJSPACOMMON_H__ */
