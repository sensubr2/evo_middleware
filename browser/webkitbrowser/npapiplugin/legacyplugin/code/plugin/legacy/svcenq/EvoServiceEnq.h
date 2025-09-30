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
*  Task/Module Name    :  Service Enquiry plugin
*  File Name           :  EvoServiceEnq.h
*  Author              :  prashanth
*
*  Description         :
*
******************************************************************************/

#ifndef _EVOSERVICEENQ_H_
#define _EVOSERVICEENQ_H_

#include "EvoNPObjBase.h"

class EvoServiceEnq : public EvoNPObjBase
{
    public:
        static NPObject* Allocate(NPP npp, NPClass *aClass);

        static NPClass _npclass;

    private:
        EvoServiceEnq();
        virtual ~EvoServiceEnq();

        bool invoke(NPIdentifier name, const NPVariant *args,
                    uint32_t argCount, NPVariant *result);
        bool hasMethod(NPIdentifier name);
        bool hasProperty(NPIdentifier name);
        bool getProperty(NPIdentifier name, NPVariant* result);

        bool getCurrentServiceInformation(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getServiceStatus(const NPVariant* args, uint32_t argCount, NPVariant* result);

        NPObject* m_serviceInfoObj;
};

#endif // _EVOSERVICEENQ_H_