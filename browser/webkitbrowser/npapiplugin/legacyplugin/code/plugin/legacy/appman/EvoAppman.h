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
*  Task/Module Name    :  Appman plugin
*  File Name           :  EvoAppman.h
*  Author              :
*
*  Description         :
*
******************************************************************************/

#ifndef _EVOAPPMAN_H_
#define _EVOAPPMAN_H_

#include "EvoNPObjBase.h"

class EvoAppman : public EvoNPObjBase
{
    public:
        static NPObject* Allocate(NPP npp, NPClass *aClass);

        static NPClass _npclass;

    private:
        EvoAppman();
        virtual ~EvoAppman();

        void event(NPN_CALLBACK_PAYLOAD* payload);
        bool invoke(NPIdentifier name, const NPVariant *args,
        uint32_t argCount, NPVariant *result);
        bool hasMethod(NPIdentifier name);
        bool hasProperty(NPIdentifier name);
        bool setProperty(NPIdentifier name, const NPVariant *value);
        bool getProperty(NPIdentifier name, NPVariant* result);

        bool getMasterApp(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getApplication(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool readApplicationMessageData(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool sendOfflineMessage(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool readOfflineMessage(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool deleteOfflineMessage(const NPVariant* args, uint32_t argCount, NPVariant* result);
        void handleAppMgrStateChange(void);
        void handleAppMgrMSgNotify(void);

        NPObject* m_app;
        NPObject* m_appMgrStateCb;
        NPObject* m_appmgrMsgCb;

};

#endif // _EVOAPPMAN_H_
