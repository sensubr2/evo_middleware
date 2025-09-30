/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  IP Config plugin
*  File Name           :  EvoIPConfig.h
*  Author              :
*
*  Description         :
*
******************************************************************************/

#ifndef _EVOIPCONFIG_H_
#define _EVOIPCONFIG_H_

#include <npapi.h>
#include <iostream>
#include <string>

using namespace std;

class EvoIPConfig : public EvoNPObjBase
{
    public:
        static NPObject* Allocate(NPP npp, NPClass *aClass);

        static NPClass  _npclass;
        string m_nameToResolve;
        NPObject* m_nameResolverCb;
        int m_errorNumber;

    private:
        EvoIPConfig();
        virtual ~EvoIPConfig();

        void event(NPN_CALLBACK_PAYLOAD* payload);
        bool invoke(NPIdentifier name, const NPVariant *args,
                                          uint32_t argCount, NPVariant *result);
        bool hasMethod(NPIdentifier name);
        bool hasProperty(NPIdentifier name);
        bool getProperty(NPIdentifier name, NPVariant* result);

        // plugin methods
        bool getHostByName(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool setServerAddress(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool ping(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getIPStatus(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getSTBIPAddress(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getDNSIPAddress(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool isDHCPEnabled(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getNetworkStatus(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool registerPingStatusHandler(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool registerNetworkStatusHandler(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool registerNameResolveHandler(const NPVariant* args, uint32_t argCount, NPVariant* result);

        // utility methods
        void resetPingData();

        NPObject* m_pingStatusCb;
        NPObject* m_networkStatusCb;
};

#endif // _EVOIPCONFIG_H_
