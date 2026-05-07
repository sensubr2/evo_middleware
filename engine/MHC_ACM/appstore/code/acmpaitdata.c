/*****************************************************************************
*  Copyright (c) 2026  : Synamedia
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MHC_ACM
*  Task/Module Name    :  ACM PAIT Data
*  File Name           :  acmpaitdata.c
*  Author              :
*  Originated          :
*
*  Description         :  Stub implementations of PAIT.xml transponder list
*                      :  data APIs. Returns ERROR until full implementation
*                      :  is available.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:          $$Author:              $$Date:                         $
*
******************************************************************************/

#include <string.h>

/* System common headers  */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"


/* Middleware specific includes */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apidev.h"
#include "apicagen.h"
#include "apidld.h"
#include "apigui.h"
#include "apisienq.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicontext.h"

/*NVRAM included*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "acmpaitdata.h"

#ifdef FEATURE_APPSTORE

STATUS MhcAcmApiPaitGetDefaultTuningData(
    _in_     BOOLEAN            is_super_lnb_data,
    _in_out_ USHORT            *entrypoint_count,
    _out_    SATELLITE_DELIVERY *default_entry_point)
{
    (void)is_super_lnb_data;
    (void)entrypoint_count;
    (void)default_entry_point;
    return ERROR;
}

STATUS MhcAcmApiPaitGetDefaultEntryPointName(
    _in_     BOOLEAN   is_super_lnb_data,
    _in_out_ USHORT   *entrypoint_count,
    _out_    UBYTE    *entry_point_names)
{
    (void)is_super_lnb_data;
    (void)entrypoint_count;
    (void)entry_point_names;
    return ERROR;
}

STATUS MhcAcmApiPaitGetDefaultEntryPointIndex(
    _out_ USHORT *startup_entry_point_index)
{
    (void)startup_entry_point_index;
    return ERROR;
}

#endif /* FEATURE_APPSTORE */
