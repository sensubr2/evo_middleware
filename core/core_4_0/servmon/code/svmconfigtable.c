/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : Servmon
*  File Name        :
*  Author           :
*  Originated       : 14/9/2012
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/
#ifdef CORE_CONFIG_TABLE_ARRAY

/* ANSI includes */
#include <assert.h>
#include <string.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdievent.h"
#if defined (IP_VOD_PLAYER_USED) && defined (CDI)
#include "shimip.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apievent.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicontext.h"
#include "apirtc.h"
#include "apiinit.h"

/* Intermodule includes*/
#include "tv_core.h"
#include "coretask.h"
#include "hx_vcr.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "rtc.h"
#include "svmevent.h"
#include "plbsvm.h"
#include "dvb.h"
#include "core_cfg.h"
#include "vodsupt.h"
#include "si_nq.h"
#include "trgsvm.h"
#include "svmdiags.h"
#include "amsmgr.h"
#include "coredbg.h"
#include "svmdvbsi.h"
/* GET - IP  CQ1134276 */

#ifdef SERVICE_GRP_DISCOVERY
#include "servgrp.h"
#endif /* SERVICE_GRP_DISCOVERY */
#include "private_data.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "pmt_rcpb.h"
#include "svmvideo.h"
#include "fro_prod.h"
#include "svmmain.h"
#include "servctrl.h"
#include "hdwrctrl.h"
#include "compctrl.h"
#include "eitscan.h"
#include "nwf_prod.h"
#ifdef ENABLE_SATCR_SUPPORT
#include "satcr.h"
#endif
#ifdef ENABLE_MHC_SUPPORT
#include "svmmhc.h"
#endif
#include "stepscan.h"
#include "dbconfig.h"
#include "dbm_svm.h"

#include "svmconfigtable.h"

static STATUS FindTableEitscNULL(TABLE_PARAM *table_array, XCONNTYPE xconn_type,BOOLEAN ts_ref_valid);
static STATUS FindTableEitscLIVE(TABLE_PARAM *table_array, XCONNTYPE xconn_type,BOOLEAN ts_ref_valid);
static STATUS FindTableStepScanNULL(TABLE_PARAM *table_array, XCONNTYPE xconn_type,BOOLEAN ts_ref_valid);
static STATUS FindTableDefaultNULL(TABLE_PARAM *table_array, XCONNTYPE xconn_type,BOOLEAN ts_ref_valid);
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For finding SCD table */
static STATUS FindTableSCD(TABLE_PARAM *table_array, XCONNTYPE xconn_type,BOOLEAN ts_ref_valid);
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
static STATUS FindTableDefaultLIVE(TABLE_PARAM *table_array, XCONNTYPE xconn_type,BOOLEAN ts_ref_valid);
static void FindStepScanTable_SDTA(TABLE_PARAM *table_array);
static void FindStepScanTable_NIT(TABLE_PARAM *table_array);
static void FindStepScanTable_BAT(TABLE_PARAM *table_array);
static void FindStepScanTable_SDTA_NIT(TABLE_PARAM *table_array);
static void FindStepScanTable_SDTA_BAT(TABLE_PARAM *table_array);
static void FindStepScanTable_NIT_BAT(TABLE_PARAM *table_array);
static void FindStepScanTable_SDTA_NIT_BAT(TABLE_PARAM *table_array);
static void FindStepScanTable_NIT_PAT(TABLE_PARAM *table_array);
static void FindStepScanTable_NONE(TABLE_PARAM *table_array);
static STATUS FindTableThirdPartyLIVE(TABLE_PARAM *table_array, XCONNTYPE xconn_type,BOOLEAN ts_ref_valid);

typedef STATUS (*FINDTABLEARRAY)(TABLE_PARAM *table_array, XCONNTYPE xconn_type,BOOLEAN ts_ref_valid);

static FINDTABLEARRAY f_table_array[] = {
                                FindTableEitscNULL,
                                FindTableEitscLIVE,
                                FindTableStepScanNULL,
                                FindTableDefaultNULL,
/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: For adding SCD table to array */
                                FindTableSCD,
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */
                                FindTableDefaultLIVE,
                                NULL
                              };

static FINDTABLEARRAY f_third_party_table_array[] = {
                                            FindTableThirdPartyLIVE,
                                            NULL
                                          };


typedef void (*FINDSTEPSCANTABLEARRAY)(TABLE_PARAM *table_array);

static FINDSTEPSCANTABLEARRAY f_stepscan_table_array[] = {
                                               FindStepScanTable_SDTA,
                                               FindStepScanTable_NIT,
                                               FindStepScanTable_BAT,
                                               FindStepScanTable_SDTA_NIT,
                                               FindStepScanTable_SDTA_BAT,
                                               FindStepScanTable_NIT_BAT,
                                               FindStepScanTable_SDTA_NIT_BAT,
                                               FindStepScanTable_NIT_PAT,
                                               FindStepScanTable_NONE,
                                               NULL
                                               };

/* The following configuration tables shall be used in ProcessNewTransportStream function */

/* Config tables for LIVE Xconnection on default frontend*/
USHORT DEFAULT_NEWTS_TABLE_ARRAY_LIVE[] = {PAT_TABLE, PMT_TABLE, AIT_TABLE, NIT_TABLE, BAT_TABLE, TDT_TABLE,
                                        SDTA_TABLE, SDT_TABLE, EITPF_TABLE, EITREF_TABLE,OOB_TABLE,
                                        EITSC_TABLE, TOT_TABLE, PDT_TABLE, CDT_TABLE,DSMCC_TABLE,
                                        DEA_TABLE, AZ_TABLE, PPV_TABLE,EITPFO_TABLE,CAT_TABLE,SKEVTB_TABLE };

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: Config tables for SCD Xconnection on default frontend only PAT and PMT is needed */
USHORT DEFAULT_NEWTS_TABLE_ARRAY_SCD[] = {PAT_TABLE, PMT_TABLE};
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

/* Config tables for Null Consumer Xconnection on default frontend*/
USHORT DEFAULT_NEWTS_TABLE_ARRAY_NULL[] = {
/* BEGIN_IRIS_DATA */
/* PURPOSE: For SCD riding on NULL xconn, need to enable PAT/PMT table collection */
#ifdef IRIS_DATA
                                        PAT_TABLE, PMT_TABLE,
#endif
/*END_IRIS_DATA*/
                                        NIT_TABLE, BAT_TABLE, TDT_TABLE,
                                        SDTA_TABLE, SDT_TABLE, EITPF_TABLE, EITREF_TABLE,OOB_TABLE,
                                        EITSC_TABLE, TOT_TABLE, PDT_TABLE, CDT_TABLE,DSMCC_TABLE,
                                        DEA_TABLE, AZ_TABLE, PPV_TABLE,EITPFO_TABLE,CAT_TABLE,SKEVTB_TABLE };

/* Config tables for Null Consumer Xconnection on EITScan */
USHORT DEFAULT_NEWTS_TABLE_ARRAY_NULL_EITSCAN[] = {EITSC_TABLE};

/* Config tables for Live Xconnection on EITScan */
USHORT DEFAULT_NEWTS_TABLE_ARRAY_LIVE_EITSCAN[] = {PAT_TABLE, PMT_TABLE, AIT_TABLE, EITSC_TABLE};

/* Config tables for Null Consumer Xconnection on Step Scan SDTA_TABLE */
USHORT DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_SDTA[] = {SDTA_TABLE};

/* Config tables for Null Consumer Xconnection on Step Scan NIT_TABLE */
USHORT DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_NIT[] = {NIT_TABLE};

/* Config tables for Null Consumer Xconnection on Step Scan BAT_TABLE */
USHORT DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_BAT[] = {BAT_TABLE};

/* Config tables for Null Consumer Xconnection on Step Scan SDTA_TABLE,NIT_TABLE */
USHORT DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_SDTA_NIT[] = {SDTA_TABLE,NIT_TABLE};

/* Config tables for Null Consumer Xconnection on Step Scan SDTA_TABLE,BAT_TABLE */
USHORT DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_SDTA_BAT[] = {SDTA_TABLE,BAT_TABLE};

/* Config tables for Null Consumer Xconnection on Step Scan NIT_TABLE,BAT_TABLE */
USHORT DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_NIT_BAT[] = {NIT_TABLE,BAT_TABLE};

/* Config tables for Null Consumer Xconnection on Step Scan SDTA_TABLE,NIT_TABLE,BAT_TABLE */
USHORT DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_SDTA_NIT_BAT[] = {SDTA_TABLE,NIT_TABLE,BAT_TABLE};

/* Config tables for Null Consumer Xconnection on Step Scan NIT_TABLE,PAT_TABLE */
USHORT DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_NIT_PAT[] = {NIT_TABLE,PAT_TABLE};

/* Config tables for LIVE Xconnection on IP frontend*/
USHORT IPTV_NEWTS_TABLE_ARRAY_LIVE[] = {PAT_TABLE, PMT_TABLE, TDT_TABLE, EITPF_TABLE, OOB_TABLE, TOT_TABLE, PDT_TABLE};

/* Config tables for TS playback */
/* ULive01465851 */
USHORT TS_PLAYBACK_TABLE_ARRAY[] = { PAT_TABLE, PMT_TABLE };

/* The following configuration tables shall be used in UpdateCommonTableXconnection function */
USHORT DEFAULT_UPDATE_COMMON_TABLE[] = { TDT_TABLE, SDT_TABLE, NIT_TABLE, BAT_TABLE, TOT_TABLE,
                                     CDT_TABLE, PDT_TABLE, AZ_TABLE,OOB_TABLE,
                                     PPV_TABLE, EIT_TABLE,SKEVTB_TABLE};

USHORT UPDATE_COMMON_TABLE_SIZE = sizeof(DEFAULT_UPDATE_COMMON_TABLE)/sizeof(USHORT);

USHORT DEFAULT_THIRD_PARTY_LIVE_TABLE[] = {PAT_TABLE, PMT_TABLE, TDT_TABLE, TOT_TABLE, DSMCC_TABLE};

extern STATUS CLIENT_GetIptvNewTsNullConsumerTableList(USHORT **table_array_ptr, USHORT *table_array_size);

/****************************************************************************
*                                                                           *
*  Function Name :  FindTableEitscNULL                                      *
*  Description   :  finds table array for NULL Xconnection on EITScan       *
*  Parameters    :  table_array, xconn_type, ts_ref_valid                   *
*  Returns       :  OK/NOT_OK                                               *
*                                                                           *
*****************************************************************************/
static STATUS FindTableEitscNULL(TABLE_PARAM *table_array, XCONNTYPE xconn_type,BOOLEAN ts_ref_valid)
{
    STATUS status = NOT_OK;

    if( (XCONNTYPE_NULL_CONSUMER == xconn_type) || (XCONNTYPE_TUNING_MONITORING == xconn_type))
    {
         if(( EitscScan_IsRunning() == TRUE ) && ts_ref_valid == TRUE )
         {
            table_array->table_array_ptr = DEFAULT_NEWTS_TABLE_ARRAY_NULL_EITSCAN;
            table_array->table_array_size = sizeof(DEFAULT_NEWTS_TABLE_ARRAY_NULL_EITSCAN)/sizeof(USHORT);
            status = OK;
         }

    }
    return status;
}

/****************************************************************************
*                                                                           *
*  Function Name :  FindTableEitscLIVE                                    *
*  Description   :  finds table array for LIVE Xconnection                  *
*  Parameters    :  table_array, xconn_type, ts_ref_valid                   *
*  Returns       :  OK/NOT_OK                                               *
*                                                                           *
*****************************************************************************/
static STATUS FindTableEitscLIVE(TABLE_PARAM *table_array, XCONNTYPE xconn_type,BOOLEAN ts_ref_valid)
{
    STATUS status = NOT_OK;

    if(( EitscScan_IsRunning() == TRUE ) && ts_ref_valid == TRUE )
    {
        table_array->table_array_ptr = DEFAULT_NEWTS_TABLE_ARRAY_LIVE_EITSCAN;
        table_array->table_array_size = sizeof(DEFAULT_NEWTS_TABLE_ARRAY_LIVE_EITSCAN)/sizeof(USHORT);
        status = OK;
    }
    return status;

}

/****************************************************************************
*                                                                           *
*  Function Name :  FindTableStepScanNULL                                   *
*  Description   :  finds table array for NULL Xconnection on step scan     *
*  Parameters    :  table_array, xconn_type, ts_ref_valid                   *
*  Returns       :  OK/NOT_OK                                               *
*                                                                           *
*****************************************************************************/
static STATUS FindTableStepScanNULL(TABLE_PARAM *table_array, XCONNTYPE xconn_type,BOOLEAN ts_ref_valid)
{
    STATUS status = NOT_OK;

    if( (XCONNTYPE_NULL_CONSUMER == xconn_type) || (XCONNTYPE_TUNING_MONITORING == xconn_type))
    {
        if(( StepScan_IsSearching() == TRUE ) && ts_ref_valid == FALSE )
        {
            GetStepScanTableArray(table_array);
            status = OK;
        }
        else
        if(( StepScan_IsSearching() == TRUE ) && ts_ref_valid == TRUE )
        {
            XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "FindTableStepScanNULL",
                "SUSPICIOUS!!!STEPSCAN"));

            status = ERROR;
        }

    }
    return status;
}

/****************************************************************************
*                                                                           *
*  Function Name :  GetStepScanTableArray                                   *
*  Description   :  finds table array for NULL Xconnection on step scan     *
*  Parameters    :  table_array                                             *
*  Returns       :  None                                                    *
*                                                                           *
*****************************************************************************/
void GetStepScanTableArray(TABLE_PARAM *table_array)
{
    FINDSTEPSCANTABLEARRAY *StepScanTableArray = f_stepscan_table_array;
    while( (*StepScanTableArray != NULL) )
    {
        (*StepScanTableArray)(table_array);
        StepScanTableArray++;
    }
}

/****************************************************************************
*                                                                           *
*  Function Name :  FindStepScanTable_SDTA                                  *
*  Description   :  finds table array for NULL Xconnection on step scan     *
*  Parameters    :  table_array                                             *
*  Returns       :  None                                                    *
*                                                                           *
*****************************************************************************/
static void FindStepScanTable_SDTA(TABLE_PARAM *table_array)
{
    if( GetStepScan_tables_to_schedule() & HOME_NETWORK_SCAN_SDTA )
    {
        table_array->table_array_ptr = DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_SDTA;
        table_array->table_array_size = sizeof(DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_SDTA)/sizeof(USHORT);
    }
}

/****************************************************************************
*                                                                           *
*  Function Name :  FindStepScanTable_NIT                                   *
*  Description   :  finds table array for NULL Xconnection on step scan     *
*  Parameters    :  table_array                                             *
*  Returns       :  None                                                    *
*                                                                           *
*****************************************************************************/
static void FindStepScanTable_NIT(TABLE_PARAM *table_array)
{
    if( GetStepScan_tables_to_schedule() & HOME_NETWORK_SCAN_NIT )
    {
        table_array->table_array_ptr = DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_NIT;
        table_array->table_array_size = sizeof(DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_NIT)/sizeof(USHORT);
    }
}

/****************************************************************************
*                                                                           *
*  Function Name :  FindStepScanTable_BAT                                   *
*  Description   :  finds table array for NULL Xconnection on step scan     *
*  Parameters    :  table_array                                             *
*  Returns       :  None                                                    *
*                                                                           *
*****************************************************************************/
static void FindStepScanTable_BAT(TABLE_PARAM *table_array)
{
    if( GetStepScan_tables_to_schedule() & HOME_NETWORK_SCAN_BAT )
    {
        table_array->table_array_ptr = DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_BAT;
        table_array->table_array_size = sizeof(DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_BAT)/sizeof(USHORT);
    }
}

/****************************************************************************
*                                                                           *
*  Function Name :  FindStepScanTable_SDTA_NIT                              *
*  Description   :  finds table array for NULL Xconnection on step scan     *
*  Parameters    :  table_array                                             *
*  Returns       :  None                                                    *
*                                                                           *
*****************************************************************************/
static void FindStepScanTable_SDTA_NIT(TABLE_PARAM *table_array)
{
    if( (GetStepScan_tables_to_schedule() & HOME_NETWORK_SCAN_SDTA) &&
        (GetStepScan_tables_to_schedule() & HOME_NETWORK_SCAN_NIT) )
    {
        table_array->table_array_ptr = DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_SDTA_NIT;
        table_array->table_array_size = sizeof(DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_SDTA_NIT)/sizeof(USHORT);
    }
}

/****************************************************************************
*                                                                           *
*  Function Name :  FindStepScanTable_SDTA_BAT                              *
*  Description   :  finds table array for NULL Xconnection on step scan     *
*  Parameters    :  table_array                                             *
*  Returns       :  None                                                    *
*                                                                           *
*****************************************************************************/
static void FindStepScanTable_SDTA_BAT(TABLE_PARAM *table_array)
{
    if( (GetStepScan_tables_to_schedule() & HOME_NETWORK_SCAN_SDTA) &&
        (GetStepScan_tables_to_schedule() & HOME_NETWORK_SCAN_BAT) )
    {
        table_array->table_array_ptr = DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_SDTA_BAT;
        table_array->table_array_size = sizeof(DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_SDTA_BAT)/sizeof(USHORT);
    }
}

/****************************************************************************
*                                                                           *
*  Function Name :  FindStepScanTable_NIT_BAT                               *
*  Description   :  finds table array for NULL Xconnection on step scan     *
*  Parameters    :  table_array                                             *
*  Returns       :  None                                                    *
*                                                                           *
*****************************************************************************/
static void FindStepScanTable_NIT_BAT(TABLE_PARAM *table_array)
{
    if( (GetStepScan_tables_to_schedule() & HOME_NETWORK_SCAN_NIT) &&
        (GetStepScan_tables_to_schedule() & HOME_NETWORK_SCAN_BAT) )
    {

        table_array->table_array_ptr = DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_NIT_BAT;
        table_array->table_array_size = sizeof(DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_NIT_BAT)/sizeof(USHORT);
    }
}

/****************************************************************************
*                                                                           *
*  Function Name :  FindStepScanTable_SDTA_NIT_BAT                          *
*  Description   :  finds table array for NULL Xconnection on step scan     *
*  Parameters    :  table_array                                             *
*  Returns       :  None                                                    *
*                                                                           *
*****************************************************************************/
static void FindStepScanTable_SDTA_NIT_BAT(TABLE_PARAM *table_array)
{
    if( (GetStepScan_tables_to_schedule() & HOME_NETWORK_SCAN_SDTA) &&
        (GetStepScan_tables_to_schedule() & HOME_NETWORK_SCAN_NIT) &&
        (GetStepScan_tables_to_schedule() & HOME_NETWORK_SCAN_BAT) )
    {

        table_array->table_array_ptr = DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_SDTA_NIT_BAT;
        table_array->table_array_size = sizeof(DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_SDTA_NIT_BAT)/sizeof(USHORT);
    }
}

/****************************************************************************
*                                                                           *
*  Function Name :  FindStepScanTable_NIT_PAT                               *
*  Description   :  finds table array for NULL Xconnection on step scan     *
*  Parameters    :  table_array                                             *
*  Returns       :  None                                                    *
*                                                                           *
*****************************************************************************/
static void FindStepScanTable_NIT_PAT(TABLE_PARAM *table_array)
{
    if( (GetStepScan_tables_to_schedule() & HOME_NETWORK_SCAN_NIT) &&
        (GetStepScan_tables_to_schedule() & HOME_NETWORK_SCAN_PAT) )
    {
        table_array->table_array_ptr = DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_NIT_PAT;
        table_array->table_array_size = sizeof(DEFAULT_NEWTS_TABLE_ARRAY_NULL_STEPSCAN_NIT_PAT)/sizeof(USHORT);
    }
}

/****************************************************************************
*                                                                           *
*  Function Name :  FindStepScanTable_NONE                                  *
*  Description   :  finds table array for NULL Xconnection on step scan     *
*  Parameters    :  table_array                                             *
*  Returns       :  None                                                    *
*                                                                           *
*****************************************************************************/
static void FindStepScanTable_NONE(TABLE_PARAM *table_array)
{
    if( (GetStepScan_tables_to_schedule() & HOME_NETWORK_SCAN_NO_TABLES))
    {
        table_array->table_array_ptr = NULL;
    }
}

/****************************************************************************
*                                                                           *
*  Function Name :  FindTableDefaultNULL                                    *
*  Description   :  finds table array for LIVE Xconnection                  *
*  Parameters    :  table_array, xconn_type, ts_ref_valid                   *
*  Returns       :  OK/NOT_OK                                               *
*                                                                           *
*****************************************************************************/
static STATUS FindTableDefaultNULL(TABLE_PARAM *table_array, XCONNTYPE xconn_type,BOOLEAN ts_ref_valid)
{
    STATUS status = NOT_OK;

    if( (XCONNTYPE_NULL_CONSUMER == xconn_type) || (XCONNTYPE_TUNING_MONITORING == xconn_type))
    {
        table_array->table_array_ptr = DEFAULT_NEWTS_TABLE_ARRAY_NULL;
        table_array->table_array_size = sizeof(DEFAULT_NEWTS_TABLE_ARRAY_NULL)/sizeof(USHORT);
        status = OK;
    }

    return status;

}

/* BEGIN_IRIS_DATA_FILTER_ON_SCD_XCONN */
/* PURPOSE: finds table array for SCD Xconnection */
/****************************************************************************
*                                                                           *
*  Function Name :  FindTableSCD                                    *
*  Description   :  finds table array for SCD Xconnection                  *
*  Parameters    :  table_array, xconn_type, ts_ref_valid                   *
*  Returns       :  OK/NOT_OK                                               *
*                                                                           *
*****************************************************************************/
static STATUS FindTableSCD(TABLE_PARAM *table_array, XCONNTYPE xconn_type,BOOLEAN ts_ref_valid)
{
    STATUS status = NOT_OK;

    if(XCONNTYPE_LDAI_SCD == xconn_type)
    {
        table_array->table_array_ptr = DEFAULT_NEWTS_TABLE_ARRAY_SCD;
        table_array->table_array_size = sizeof(DEFAULT_NEWTS_TABLE_ARRAY_SCD)/sizeof(USHORT);
        status = OK;
    }
    return status;

}
/* END_IRIS_DATA_FILTER_ON_SCD_XCONN */

/****************************************************************************
*                                                                           *
*  Function Name :  FindTableDefaultLIVE                                    *
*  Description   :  finds table array for LIVE Xconnection                  *
*  Parameters    :  table_array, xconn_type, ts_ref_valid                   *
*  Returns       :  OK/NOT_OK                                               *
*                                                                           *
*****************************************************************************/
static STATUS FindTableDefaultLIVE(TABLE_PARAM *table_array, XCONNTYPE xconn_type,BOOLEAN ts_ref_valid)
{
    table_array->table_array_ptr = DEFAULT_NEWTS_TABLE_ARRAY_LIVE;
    table_array->table_array_size = sizeof(DEFAULT_NEWTS_TABLE_ARRAY_LIVE)/sizeof(USHORT);
    return OK;
}

/****************************************************************************
*                                                                           *
*  Function Name :  FindTableThirdPartyLIVE                                 *
*  Description   :  finds table array for Third party LIVE Xconnection      *
*  Parameters    :  table_array, xconn_type, ts_ref_valid                   *
*  Returns       :  OK/NOT_OK                                               *
*                                                                           *
*****************************************************************************/
static STATUS FindTableThirdPartyLIVE(TABLE_PARAM *table_array, XCONNTYPE xconn_type, BOOLEAN ts_ref_valid)
{
    table_array->table_array_ptr = DEFAULT_THIRD_PARTY_LIVE_TABLE;
    table_array->table_array_size = sizeof(DEFAULT_THIRD_PARTY_LIVE_TABLE)/sizeof(USHORT);
    return OK;
}

/****************************************************************************
*                                                                           *
*  Function Name :  FindTableArrayOnSatelliteFrontend                           *
*  Description   :  finds table array on default frontend                   *
*  Parameters    :  CORE_CONNECTION * pcc, TABLE_PARAM *table_array         *
*  Returns       :  OK/NOT_OK                                               *
*                                                                           *
*****************************************************************************/
STATUS FindTableArrayOnSatelliteFrontend(CORE_CONNECTION *pcc, TABLE_PARAM *table_array)
{
    BOOLEAN ts_ref_valid = FALSE;
    XCONNTYPE xconn_type;
    FINDTABLEARRAY *GetTableArray = f_table_array;
    STATUS status = NOT_OK;
    XC_FRONTEND_PRODUCER * pprod=NULL;

    pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
    ts_ref_valid = pprod->current_service.tsref_valid;

    if(OK == XCGetXconnType(pcc->xconnection, &xconn_type))
    {
        if(GetThirdPartyPurchaseStatus() == TRUE)
        {
            /* For third party servie status we need to override the table array with third
            party table array rather than home network table array */
            GetTableArray = f_third_party_table_array;
        }
        else if(StepScan_IsSearchStarted() == TRUE)
        {
            /* If stepscan is in progress we need to get the tables scheduled for scanning.
            We need to refer to f_stepscan_table_array for getting the table array */
            GetStepScanTableArray(table_array);
            status = OK;
        }

        while( (*GetTableArray != NULL) && (status == NOT_OK) )
        {
            status = (*GetTableArray)(table_array, xconn_type,ts_ref_valid);
            GetTableArray++;
        }
    }
    return status;
}

/****************************************************************************
*                                                                           *
*  Function Name :  FindTableArrayIPMulticast                               *
*  Description   :  finds table array on default frontend                   *
*  Parameters    :  CORE_CONNECTION * pcc, TABLE_PARAM *table_array         *
*  Returns       :  OK/NOT_OK                                               *
*                                                                           *
*****************************************************************************/
STATUS FindTableArrayOnIPFrontend(CORE_CONNECTION *pcc, TABLE_PARAM *table_array)
{
    BOOLEAN ts_ref_valid = FALSE;
    XCONNTYPE xconn_type;
    STATUS status = NOT_OK;
    XC_FRONTEND_PRODUCER * pprod=NULL;

    pprod = (XC_FRONTEND_PRODUCER *)(pcc->pprod);
    ts_ref_valid = pprod->current_service.tsref_valid;

    if(StepScan_IsSearchStarted() == TRUE)
    {
        GetStepScanTableArray(table_array);
        status = OK;
    }
    else
    {
        if(OK == XCGetXconnType(pcc->xconnection, &xconn_type))
        {
            if( xconn_type == XCONNTYPE_NULL_CONSUMER )
            {
                status = CLIENT_GetIptvNewTsNullConsumerTableList(&table_array->table_array_ptr,&table_array->table_array_size);
                if(OK != status)
                {
                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"FindTableArrayOnIPFrontend", "CLIENT_GetIptvNewTsNullConsumerTableList failed"));
                }
            }
            else
            {
                table_array->table_array_ptr = IPTV_NEWTS_TABLE_ARRAY_LIVE;
                table_array->table_array_size = sizeof(IPTV_NEWTS_TABLE_ARRAY_LIVE)/sizeof(USHORT);
            }
        }
    }
    return status;
}

/************************************************************************
*                                                                                                 				*
*  Function Name :  FindTableArrayOnMemoryFrontendForTS            				*
*  Description   :  finds table array on default frontend                     				*
*  Parameters    : TABLE_PARAM *table_array                                				*
*  Returns       :  OK/NOT_OK                                                        				*
*                                                                                                 				*
*************************************************************************/
void FindTableArrayOnMemoryFrontendForTS(TABLE_PARAM *table_array)
{

    table_array->table_array_ptr = TS_PLAYBACK_TABLE_ARRAY;
    table_array->table_array_size = sizeof(TS_PLAYBACK_TABLE_ARRAY)/sizeof(USHORT);

}
#endif


