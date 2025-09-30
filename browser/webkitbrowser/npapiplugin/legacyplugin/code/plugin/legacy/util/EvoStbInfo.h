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
*  File Name           :  EvoStbInfo.h
*  Author              :
*
*  Description         :
*
******************************************************************************/

#ifndef _EVOSTBINFO_H_
#define _EVOSTBINFO_H_

#include "EvoNPObjBase.h"

class EvoStbInfo : public EvoNPObjBase
{
    public:
        static NPObject* Allocate(NPP npp, NPClass *aClass);
        static NPClass  _npclass;

    private:
        EvoStbInfo();
        virtual ~EvoStbInfo();

        bool invoke(NPIdentifier name, const NPVariant *args,
                    uint32_t argCount, NPVariant *result);
        bool hasMethod(NPIdentifier name);

        bool isHdBox(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getActiveResolution(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getStbIdentity(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getSTBLang(const NPVariant* args, uint32_t argCount, NPVariant* result);
};
#endif // _EVOSTBINFO_H_

