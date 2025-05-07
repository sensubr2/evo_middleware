/*******************************************************************************
 *            Copyright (c) 2015       :  CISCO                                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file mock_eitpf_nq.h
 *
 *  This module is responsible for handling the XCATALOG and XRCM notifications
 *  and propagating processed events to clients
 *
 *
 *  $$Author: Ramesh K $
 */

/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/


#ifndef _MOCK_EITPF_NQ_H_
#define _MOCK_EITPF_NQ_H_

#include <ctype.h>
#include <string.h>
#include <stdio.h>

/* General includes */
#include "type.h"
#include "device.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apirtc.h"

/* Intermodule includes */
#include "tv_core.h"
//#include "enqutils.h"
#include "database.h"
#include "dvb.h"
#include "xt_t048.h"
#include "sienq.h"
#include "si_nq.h"
#include "eitscan.h"
#include "eitsc.h"
#include "rtc.h"
#include "coredbg.h"
#include "xconn.h"
#include "cmi_cmm.h"
#include "svmevent.h"
#include "core_cfg.h"
#include "crcommon.h"
#include "eitevent.h"
#include "ucos.h"
#ifdef IP_CMDC_SI_CLIENT
#include "oob.h"
#include "cal_sienq.h"
#endif

#ifdef ENABLE_MEDIA_GATEWAY
#include "ca_core.h"
#include "hnsm_common.h"
#include "svmhnsm.h"
#endif
/* ENABLE_MEDIA_GATEWAY */


/*******************************************************************************
*                            Structure Definiions                              *
********************************************************************************/
#ifdef CORE_CONFIG_SERIES_LINK_FEATURE_SUPPORT
void NPM_UpdateSeriesLinkNameByEpisodeNo(
                                     IRDETO_SERIAL_LINK link_info,
                                     UBYTE *event_name,
                                     UBYTE event_name_length,
                                     UBYTE *event_name_with_episode_num,
                                     USHORT* serial_link_event_cnt)
{
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_checkExpectParamValue(
                                                            "UpdateSeriesLinkNameByEpisodeNo",
                                                            3,
                                                            &event_name_length,
                                                            sizeof(UBYTE))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_checkExpectParamValue() failed with npf_status: %d", npf_status));
    }


}
#endif

#endif /*_MOCK_EITPF_NQ_H_*/

