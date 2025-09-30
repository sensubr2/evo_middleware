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
*  Task/Module Name    : dai-sdk-player/test
*  File Name           : player-test-session-mock.c
*  Author              : Pravin Chenthilkumar
*  Originated          :
*  Description         : This file provides mock implementation of DAI-SESSION.
*
******************************************************************************/
#include "iris-impl-test-core-mock.h"
//#include <stdint.h>
//#include <time.h>
//#include <sys/time.h>

//#include "ucos.h"

#include <sys/time.h>   /* For 'struct timeval' used in 'ucos.h' */

/* External dependencies */
#include "ucos.h"
#include "hditype.h"
#include "hdievent.h"
#include "apitype.h"
#include "apisvm.h"
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "api_dai_sdk.h"
#include "dvb.h"


#include "ca_core.h"
//#include "systemitc_api.h"
//#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemtime.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */


/* ========================================================================= */
/*                            STATIC AND GLOBAL VARIABLES                    */
/* ========================================================================= */
static MW_NOTIFY_TIME_AVAILABLE_FUNC f_time_callback_fn = NULL;

/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */

/* ========================================================================= */
/*                          FUNCTIONS DEFINITIONS                            */
/* ========================================================================= */



USHORT CORE_RegisterNotifyTimeAvailable(MW_NOTIFY_TIME_AVAILABLE_FUNC time_callback_fn)
{
    f_time_callback_fn = time_callback_fn;
    return OK;
}


void IRIS_IMPL_CORE_MOCK_NotifyTimeAvailable(void)
{
    NDS_TIME nds_time;

    f_time_callback_fn(&nds_time);
}


