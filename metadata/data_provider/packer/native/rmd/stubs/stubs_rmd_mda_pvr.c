/******************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 *******************************************************************************
 *
 *       Project Name : MDM
 *       File Name    : stubs_rmd_mda_pvr.c
 *       Author       : Shruthi Muralidhara
 *       Created      : 12/10/2015
 *       Originated   :
 *       Description  : RMD PVR stub file
 *
 *******************************************************************************/

/* Std includes */
#include "type.h"

/* ANSI Includes */
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <nds/xstd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_ffs.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "sqlite3.h"
#include "apiofs.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "appevent.h"
#include "applog.h"
#include "diag_log.h"

/* RMD Internal Includes */
#include "rmd_log.h"
#include "dp_mdm.h"
#include "dp_mdm_internal.h"
#include "rmd_mda_pvr.h"

DP_RMD_STATUS RMD_MDA_PVR_DestroyRequest(
                                    DP_RMD_REQUEST_INFO_NODE *  request_node)
{
    return DP_RMD_STATUS_NOT_OK;
}

