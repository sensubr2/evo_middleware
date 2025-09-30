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
*  File Name           :  SWUpgradeParams.hpp
*  Author              :  apradiph
*
*  Description         :  Declarations for SWUpgradeParams
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/


#ifndef __SWUPGRADE_PARAMS__
#define __SWUPGRADE_PARAMS__

#include"SWupgrade_common.h"

typedef struct
{
    /** major version number of upgrade image*/
    uint8_t majorVersionNum;
    /** minor version number of upgrade image */
    uint8_t minorVersionNum;
    /** release number of upgrade image */
    uint8_t swReleaseNum;
}SW_VERSION;

class SWUpgradeParams
{
    public:
        SWUPGRADE_SOURCE_TYPE sourceType;
        std::vector< uint8_t > metaData;
        SW_VERSION targetVersion;

    public:
        SWUpgradeParams();
        virtual RF4CE_STATUS SetUpgradeParams(const std::vector< uint8_t >& upgradeSrc)=0;
        virtual void * GetUpgradeParams()=0;
        virtual SWUPGRADE_SOURCE_TYPE GetUpgradeSourceType()=0;
};

#endif /* !__SWUPGRADE_PARAMS__ */

