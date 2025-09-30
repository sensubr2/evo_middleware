/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :
*  File Name           :  RegisterMetaTypes.cpp
*  Author              :  Ruchi Gupta
*  Originated          :
*
*  Description         :  LoggingService meta type is registered here.
*
******************************************************************************/

#include <QMetaType>

#include "RegisterMetaTypes.h"
#include "LoggingService.h"

void registerMetaTypes()
{
    // Register here all your Services
    qRegisterMetaType<LoggingService>("Logging_Service");
}

