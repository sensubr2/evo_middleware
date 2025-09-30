/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  Clarissa Logging Proxy
*  File Name           :  DiscoveryParamsProvider.h
*  Author              :  Ruchi Gupta
*  Originated          :  24/03/22
*
*  Description         :  This class is responsible for ffor providing discovery
*                         parameters
*
******************************************************************************/
#ifndef DISCOVERY_PARAMS_PROVIDER_H_
#define DISCOVERY_PARAMS_PROVIDER_H_

#include "ccl/DiscoveryParamsSupplier.h"

class DiscoveryParamsProvider : public CCL::DiscoveryParamsSupplier {
public:
    virtual std::string getDiscoveryUrl() override
    {
        return m_url;
    }

    void setDiscoveryUrl(const std::string& url)
    {
        m_url = url;
    }

    virtual ~DiscoveryParamsProvider()
     {}

private:
    std::string m_url;
};

#endif
