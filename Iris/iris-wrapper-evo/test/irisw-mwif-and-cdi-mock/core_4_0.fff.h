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
*  File Name           : core_4_0.fff.h
*  Author              : Pravin Chenthilkumar
*  Originated          :
*  Description         : Generates fake implementations for api_4_0 and core_4_0
*                        interfaces using Fake Function Framework (FFF).
*
******************************************************************************/

#include "fake-framework/fff.h"

/* XTV includes */
#include "xtvtypes.h"   /* For XCONNECTION */

/* HDISHIM includes */
#include "type.h"
#include "hditype.h"
/* Replacing PTS to HDI_PTS_UNUSED in HDI headers to avoid namespace conflict with
   CDI headers which are included next. We do not use HDI PTS so this is ok */
#define PTS HDI_PTS_UNUSED
#include "hdidemux.h"
#undef PTS


/* HDI_STATUS COREResolveXconnectionXt(XCONNECTION xconnection, DEVICE_NO *demux_device,
                                       PRODUCER_DEV_TYPE *prod_type, DEVICE_NO *prod_device,
                                       CONSUMER_DEV_TYPE *cons_type, DEVICE_NO *cons_device) */
DECLARE_FAKE_VALUE_FUNC(HDI_STATUS, COREResolveXconnectionXt, XCONNECTION, DEVICE_NO*,
                        PRODUCER_DEV_TYPE*, DEVICE_NO*,
                        CONSUMER_DEV_TYPE*, DEVICE_NO*);
