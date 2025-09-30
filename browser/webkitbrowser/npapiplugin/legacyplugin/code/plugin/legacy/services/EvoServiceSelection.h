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
*  File Name           :  EvoServiceSelection.h
*  Author              :
*
*  Description         :
*
******************************************************************************/

#ifndef _EVOSERVICESELECTION_H_
#define _EVOSERVICESELECTION_H_

#include "EvoNPObjBase.h"

class EvoServiceSelection : public EvoNPObjBase
{
    public:
        static NPObject* Allocate(NPP npp, NPClass *aClass);
        static NPClass  _npclass;

    private:
        EvoServiceSelection();
        virtual ~EvoServiceSelection();

        bool hasProperty(NPIdentifier name);
        bool getProperty(NPIdentifier name, NPVariant *value);

        void event(NPN_CALLBACK_PAYLOAD* payload);
        bool invoke(NPIdentifier name, const NPVariant *args,
                                       uint32_t argCount, NPVariant *result);
        bool hasMethod(NPIdentifier name);

        bool tune(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool registerServiceStatusHandler(const NPVariant* args,
                                          uint32_t argCount, NPVariant* result);
        bool isSignalLocked(const NPVariant* args, uint32_t argCount,
                            NPVariant* result);
        bool tuneByDeliveryDescriptor(const NPVariant* args, uint32_t argCount,
                                      NPVariant* result);
        NPObject *m_svcCbObj;
        int      m_startPageDelay;
        int      m_waitPageDelay;
};
#endif // _EVOSERVICESELECTION_H_

