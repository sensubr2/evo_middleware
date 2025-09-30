/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : dai-sdk
*  Task/Module Name    : dai-sdk-mpl-evolution/test
*  File Name           : core_4_0.fff.c
*  Author              : Pravin Chenthilkumar
*  Originated          :
*  Description         : Generates fake implementations for api_4_0 and core_4_0
*                        interfaces using Fake Function Framework (FFF).
*
******************************************************************************/

#include "mpl-test-fff.h"
#include "core_4_0.fff.h"

DEFINE_FFF_GLOBALS;

DEFINE_FAKE_VALUE_FUNC(HDI_STATUS, COREResolveXconnectionXt, XCONNECTION, DEVICE_NO*,
                       PRODUCER_DEV_TYPE*, DEVICE_NO*,
                       CONSUMER_DEV_TYPE*, DEVICE_NO*);

void CORE_4_0_FFF_Reset(void)
{
    RESET_FAKE(COREResolveXconnectionXt);
}
