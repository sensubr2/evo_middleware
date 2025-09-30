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
*  File Name           :  EvoServiceInfo.h
*  Author              :  prashanth
*
*  Description         :
*
******************************************************************************/

#ifndef _EVOSERVICEINFO_H_
#define _EVOSERVICEINFO_H_

#include "EvoNPObjBase.h"

class EvoServiceInfo : public EvoNPObjBase
{
    public:
        static NPObject* Allocate(NPP npp, NPClass *aClass);

        static NPClass _npclass;
        GENRE_SCH_GRID_EVENT m_gridEvent;
    
    private:
        EvoServiceInfo();
        virtual ~EvoServiceInfo();

        bool invoke(NPIdentifier name, const NPVariant *args,
                    uint32_t argCount, NPVariant *result);
        bool hasMethod(NPIdentifier name);
        bool hasProperty(NPIdentifier name);
        bool getProperty(NPIdentifier name, NPVariant* result);

        bool getEventInformation(const NPVariant* args, uint32_t argCount, NPVariant* result);

        SERVICE_REF m_serviceReference;
};

#endif // _EVOSERVICEINFO_H_