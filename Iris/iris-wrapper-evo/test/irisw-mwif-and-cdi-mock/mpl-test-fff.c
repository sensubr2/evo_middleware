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
*  File Name           : mpl-test-fff.c
*  Author              : Pravin Chenthilkumar
*  Originated          :
*  Description         : Provides interface to reset all fake functions.
*
******************************************************************************/

#include "mpl-test-fff.h"

#include "fake-framework/fff.h"
DEFINE_FFF_GLOBALS;

void MPL_TEST_FFF_ResetFakes(void)
{
    CDI_PROXY_FFF_Reset();
    HDI_CDI_SHIM_FFF_Reset();
}
