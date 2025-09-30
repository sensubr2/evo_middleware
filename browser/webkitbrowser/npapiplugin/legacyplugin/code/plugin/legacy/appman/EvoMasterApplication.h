/*****************************************************************************
*  Copyright (c) 2013  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  NPAPI plugin
*  File Name           :  EvoMasterApplication.h
*  Author              :
*
*  Description         :
*
******************************************************************************/

#ifndef _EVOMASTERAPPLICATION_H_
#define _EVOMASTERAPPLICATION_H_

#include "EvoNPObjBase.h"

class EvoMasterApplication: public EvoNPObjBase
{

    public:
        EvoMasterApplication(ULONG appln_handle);
        virtual ~EvoMasterApplication();

        static NPObject* Allocate(NPP npp, NPClass *aClass);

        static NPClass  _npclass;
        ULONG m_appHandle;

    private:
        bool invoke(NPIdentifier name, const NPVariant *args,
            uint32_t argCount, NPVariant *result);
        bool hasMethod(NPIdentifier name);

        bool getMasterAppState(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool sendMessage(const NPVariant* args, uint32_t argCount, NPVariant* result);
};

#endif // _EVOMASTERAPPLICATION_H_
