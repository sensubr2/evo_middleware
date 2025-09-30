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
*  File Name           :  EvoKeyConfigurator.h
*  Author              :
*
*  Description         :
*
******************************************************************************/

#ifndef _EVOKEYCONFIGURATOR_H_
#define _EVOKEYCONFIGURATOR_H_

#include "EvoNPObjBase.h"

class EvoKeyConfig : public EvoNPObjBase
{
    public:
        static NPObject* Allocate(NPP, NPClass*);
        static NPClass  _npclass;

    private:
        EvoKeyConfig();
        virtual ~EvoKeyConfig();

        bool invoke(NPIdentifier name, const NPVariant *args,
                    uint32_t argCount, NPVariant *result);
        bool hasProperty(NPIdentifier name);
        bool getProperty(NPIdentifier name, NPVariant* result);
        bool hasMethod(NPIdentifier name);

        // Plugin Methods
        bool defaultKeyHandling(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool registerKeyEventList(const NPVariant* args, uint32_t argCount, NPVariant* result);

        //utility Methods
        void keyConfigResetState();
        void getArrayValue(int arrLength, NPObject* arrayObject, NPVariant* result);
};

bool keyConfigSearchKeyFromList(int keyCode, bool isNonDefaultKey);
#endif // _EVOKEYCONFIGURATOR_H_

