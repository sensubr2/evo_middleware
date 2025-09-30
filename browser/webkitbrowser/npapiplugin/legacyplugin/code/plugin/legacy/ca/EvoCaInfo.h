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
*  Task/Module Name    :  CA info plugin
*  File Name           :  EvoCaInfo.h
*  Author              :
*
*  Description         :
*
******************************************************************************/

#ifndef _EVOCAINFO_H_
#define _EVOCAINFO_H_

#include <npapi.h>

class EvoCaInfo : public EvoNPObjBase
{
    public:
        static NPObject* Allocate(NPP npp, NPClass *aClass);
        static NPClass  _npclass;

    private:
        EvoCaInfo();
        virtual ~EvoCaInfo();

        void event(NPN_CALLBACK_PAYLOAD* payload);
        bool invoke(NPIdentifier name, const NPVariant *args,
                                          uint32_t argCount, NPVariant *result);
        bool hasMethod(NPIdentifier name);
        bool hasProperty(NPIdentifier name);
        bool getProperty(NPIdentifier name, NPVariant* result);

        bool getCardStatus(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getCurrentCAStatus(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getSmartCardID(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getCaStbId(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getParentalRating(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getCardCheckDigit(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool getRegionBitStatus(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool registerCaStatusHandler(const NPVariant* args, uint32_t argCount, NPVariant* result);
        bool registerCardStatusHandler(const NPVariant* args, uint32_t argCount, NPVariant* result);

        NPObject* m_cardStatusCb;
        NPObject* m_caEventCb;
};

#endif // _EVOCAINFO_H_
