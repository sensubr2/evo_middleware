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
*  Task/Module Name    :  Sysutil plugin
*  File Name           :  EvoSysUtil.h
*  Author              :
*
*  Description         :
*
******************************************************************************/

#ifndef _EVOSYSUTIL_H_
#define _EVOSYSUTIL_H_

#include <npapi.h>

class EvoSysUtil : public EvoNPObjBase
{

    public:
        static NPObject* Allocate(NPP, NPClass*);

        static NPClass  _npclass;

    private:
        EvoSysUtil();
        virtual ~EvoSysUtil();

        bool invoke(NPIdentifier name, const NPVariant *args,
            uint32_t argCount, NPVariant *result);
        bool hasMethod(NPIdentifier name);

        bool setMuteStatus(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getMuteStatus(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool setVolumeLevel(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getVolumeLevel(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool logAMSData(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getTickCount(const NPVariant* args, uint32_t argCount, NPVariant* result);
};

#endif // _EVOSYSUTIL_H_

