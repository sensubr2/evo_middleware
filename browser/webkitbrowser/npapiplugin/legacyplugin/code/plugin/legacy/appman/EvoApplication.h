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
*  File Name           :  EvoApplication.h
*  Author              :
*
*  Description         :
*
******************************************************************************/

#ifndef _EVOAPPLICATION_H_
#define _EVOAPPLICATION_H_

#include "EvoNPObjBase.h"

class EvoApplication : public EvoNPObjBase
{

    public:
        EvoApplication(ULONG appln_handle);
        virtual ~EvoApplication();

        static NPObject* Allocate(NPP npp, NPClass *aClass);

        static NPClass  _npclass;
        ULONG m_appHandle;

    private:
        bool invoke(NPIdentifier name, const NPVariant *args,
            uint32_t argCount, NPVariant *result);
        bool hasMethod(NPIdentifier name);

        bool getAppState(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool setFocus(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool show(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool hideApp(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool terminateApp(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool sendMessage(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool setActiveBounds(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getActiveBounds(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getInputBounds(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getOutputBounds(const NPVariant* args, uint32_t argCount, NPVariant* result);
};

#endif // _EVOAPPLICATION_H_
