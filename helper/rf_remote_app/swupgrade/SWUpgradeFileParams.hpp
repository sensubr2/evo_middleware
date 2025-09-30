/*****************************************************************************
*  Copyright(c) 2018  : Cisco Video Technologies Pvt :Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DBS
*  Task/Module Name    :  RF4CE/SWUpgrade
*  File Name           :  SWUpgradeFileParams.hpp
*  Author              :  apradiph
*
*  Description         :  Declaration of file related SWUpgrade parameters
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/


#ifndef __SWUPGRADE_FILE_PARAMS__
#define __SWUPGRADE_FILE_PARAMS__

#include"SWupgrade_common.h"
#include"SWUpgradeParams.hpp"


class SWUpgradeFileParams : public SWUpgradeParams
{

    public:
        SWUpgradeFileParams();

        RF4CE_STATUS SetUpgradeParams(const std::vector< uint8_t >& upgradeSrc);
        void * GetUpgradeParams();
        SWUPGRADE_SOURCE_TYPE GetUpgradeSourceType();
        virtual ~SWUpgradeFileParams();
};

#endif /* !__SWUPGRADE_FILE_PARAMS__ */

