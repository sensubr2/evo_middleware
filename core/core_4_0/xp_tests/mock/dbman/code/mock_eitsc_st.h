/*******************************************************************************
 *            Copyright (c) 2015       :  CISCO                                *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file mock_eitsc_st.h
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


#ifndef _MOCK_EITSC_ST_H_
#define _MOCK_EITSC_ST_H_

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#include "hdievent.h"
#ifdef CDI
#include "hdishim_demux.h"
#endif

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apidbm.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apisvm.h"
#ifdef CDB_USED
#include "apicdb.h"
#endif

/* Intermodule includes */
#include "database.h"
#include "eitscan.h"
#include "eitsc.h"
#include "dbconfig.h"
//#include "enqutils.h"
#include "tv_core.h"
#include "xt_t048.h"
#include "coretask.h"
#ifdef TRUST_EITSC_FLAG_FROM_SDT
#include "sienq.h"
#include "si_nq.h"
#endif /*TRUST_EITSC_FLAG_FROM_SDT*/
#include "ca_core.h"
#include "mhcmwif.h"
#ifdef EITSC_FAST_LOAD
#include "eitscfl.h"
#endif
#include "coredbg.h"
#include "crcommon.h"
#ifdef CDB_USED
#include "cdb.h"
#endif

/* Intramodule includes */
#include "section.h"
#include "subtable.h"
#include "table.h"
#ifdef EITSC_OPEN_FILTER_MONITORING
#include "ts_db.h"
#include "svc_db.h"
#include "eit_db.h"
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */
#include "eitsc_tb.h"
#include "eitsc_st.h"
#include "schduler.h"
#include "eitdata.h"


USHORT NPM_GetEitScDays(DB_ACCESS_CONTROL *db_access)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    USHORT  days = 1;
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue("GetEitScDays",
                                                                    &days, sizeof(days))))
    {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
                npf_status));
    }
    return days;
}

#endif /*_MOCK_EITSC_ST_H_*/
