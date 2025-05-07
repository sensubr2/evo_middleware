/*******************************************************************************
 *            Copyright (c) 2015       :  CISCO                                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file mock_eitevent.h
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


#ifndef _MOCK_EITEVENT_H_
#define _MOCK_EITEVENT_H_


#include "string.h"

#include <ctype.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apidbm.h"
#include "apiinit.h"

#ifdef CDB_USED
#include "apicdb.h"
#endif
#include "apirtc.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "database.h"
#include "eitscan.h"
#include "eitsc.h"
#include "crcommon.h"
#include "enqutils.h"
#include "xt_t048.h"
#include "sienq.h"
#ifdef ENABLE_EITDB_SUPPORT
#include "eitdb_norm.h"
#endif
#include "si_nq.h"
#include "huffman.h"
#include "dvb.h"
#include "rtc.h"
#include "crtimes.h"
#include "coredbg.h"
#include "core_cfg.h"
#ifdef CDB_USED
#include "cdb.h"
#endif

/* Intramodule  includes */
#include "eitevent.h"

#ifdef ENABLE_EMD_SUPPORT
#include "hdisectn.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif
#include "section.h"
#include "subtable.h"
#include "table.h"
#include "eitsc_tb.h"
#include "eitsc_st.h"

#include "system_common.h"
#include "event_db.h"
#include "crc_db.h"

#endif /* ENABLE_EMD_SUPPORT */

/*******************************************************************************
*                            Structure Definiions                              *
********************************************************************************/

static STATUS NPM_StoreNormEvent(
                    DB_ACCESS_CONTROL *db_access,
                    EIT_EVT_NORM *event,
                    SHORT_EVENT *event_info,UBYTE *content_data,USHORT content_length,
                    UBYTE *repeat_data, USHORT repeat_data_length,
                    UBYTE *xtv_record_replay_info,USHORT record_replay_info_length,
                    UBYTE *extended_info_data, USHORT extended_info_length,
                    UBYTE *bdl_data, USHORT bdl_length)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    STATUS init_status = OK;
    /*
    ** Check the paramter value with default value without condition.   
    */
    if (NPF_STATUS_OK != (npf_status = NPF_API_checkExpectParamValue("StoreNormEvent",
                                                                         5,
                                                                         &content_length,
                                                                         sizeof(USHORT))))
    {
        NPF_ERROR_PRINT(("ERROR NPF_API_checkExpectParamValue() failed with npf_status: %d", npf_status));
        init_status = NOT_OK;
    }
    return init_status;
}

static STATUS NPM_StoreNormEventInfoInCDB(
                    DB_ACCESS_CONTROL *access, 
                    CDB_NORMAL_EVENT_INFO *cdb_eit_norm)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    STATUS    status = OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue("StoreNormEventInfoInCDB",
                                                                         &status,
                                                                         sizeof(status))))
    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d", npf_status));
            status = NOT_OK;
    }
    return status;
}

#endif /*_MOCK_EITEVENT_H_*/

