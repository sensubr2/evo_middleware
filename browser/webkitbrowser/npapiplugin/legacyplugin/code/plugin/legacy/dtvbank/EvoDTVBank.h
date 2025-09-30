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

#ifndef _EVODTVBANK_H_
#define _EVODTVBANK_H_

#include <npapi.h>
#include "EvoNPObjBase.h"

#ifdef WEBKIT_BROWSER_ENABLE_DTVBANK_PLUGIN

class EvoDTVBank : public EvoNPObjBase
{

public:
        static NPObject* Allocate(NPP, NPClass*);
        static NPClass  _npclass;

	private:
    	EvoDTVBank();
    	virtual ~EvoDTVBank();

        bool invoke(NPIdentifier name, const NPVariant *args,
            uint32_t argCount, NPVariant *result);
        bool hasMethod(NPIdentifier name);

    	bool transact(const NPVariant* args, NPVariant* result);
};
#endif

#endif // _EVODTVBANK_H_
