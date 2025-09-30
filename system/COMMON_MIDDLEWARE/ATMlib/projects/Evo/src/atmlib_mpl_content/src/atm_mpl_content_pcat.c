/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: This component is an implementation for campaign 
	data base so it will be called in shourt CDB (insted of ATM_MPL_CAT) 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "atm_debug.h"

/* project include files */
#include "systemlocator.h"
#include "atmlib_mpl_content.h"
#ifdef ENABLE_DIAG_BDL_PROBE
#include "diag_bdl_probe.h"
#endif /*ENABLE_DIAG_BDL_PROBE*/

/* Xtv related header files */
#include "xtv1_037.h"
#include "xtvtypes.h"
#include "bdlmgr_common.h"
#include "xdebug_ng.h"
#include "xtvser_common.h"
#include "xdb.h"
#include "xinfo.h"
#include "x37_ctlg.h"
#include "ctlg.h"

#include "content_pcat.h"

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_asset_state_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID



#define XTV_ATM_CATALOG_BDL             "atm_bdl_catalog"
#define ATM_KEEP_DYNAMIC_ADS            "dynamic_ads"
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XCATHANDLE SyncDelPcatViewHandle = XCATHANDLE_ILLEGAL;
static XCATHANDLE   GetInfoPcatViewHandle = XCATHANDLE_ILLEGAL;


/* This variable used to synchronize PCAT with CMP DB. */
XULONG num_items_in_view;
XULONG num_items_counter;

/*********************** API functions ***********************/
/*****************************************************************************/
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_PCAT_Init(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_PCAT_Init)
    ATM_LOG_LOW_REPORT_0("Start");
    SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
    XSTATUS stat;

    stat = XCATALOG_Open(&SyncDelPcatViewHandle, (const XUCHAR *)XTV_ATM_CATALOG_BDL);

    ATM_XERR_CHECK_RAISE(stat == X_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

    stat = XCATALOG_FilterSortType (SyncDelPcatViewHandle ,E_XFILTER_AD_ASSET,E_XSORT_NONE);

    ATM_XERR_CHECK_RAISE(stat == X_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
    stat = XCATALOG_Open(&GetInfoPcatViewHandle,(const XUCHAR *)ATM_KEEP_DYNAMIC_ADS); 
    ATM_XERR_CHECK_RAISE(stat == X_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
    stat = XCATALOG_FilterSortType (GetInfoPcatViewHandle ,E_XFILTER_AD_ASSET_KEEP,E_XSORT_NONE);

    ATM_XERR_CHECK_RAISE(stat == X_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

    ATM_EXIT_POINT
    ATM_LOG_FN_EXIT(status);
    return status;
}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_PCAT_Term(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_PCAT_Term)
    ATM_LOG_LOW_REPORT_0("Start");
    XSTATUS stat = X_OK;

    SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;

    if (SyncDelPcatViewHandle != XCATHANDLE_ILLEGAL)
        stat = XCATALOG_Close(SyncDelPcatViewHandle);

     ATM_XERR_CHECK_RAISE(stat == X_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

    if (GetInfoPcatViewHandle != XCATHANDLE_ILLEGAL)
        stat = XCATALOG_Close(GetInfoPcatViewHandle);

    ATM_XERR_CHECK_RAISE(stat == X_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

    ATM_EXIT_POINT
    ATM_LOG_FN_EXIT(status);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_GetXcatHandle (XCATHANDLE *cat_handle _out_)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_GetXcatHandle)
    SYSTEM_STATUS status    = ATMLIB_MPL_CONTENT_STATUS_OK;

    ATM_XERR_CHECK_RAISE(SyncDelPcatViewHandle != XCATHANDLE_ILLEGAL , status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

    *cat_handle =  SyncDelPcatViewHandle ;

    ATM_EXIT_POINT

    return status;

}
SYSTEM_STATUS ATMLIB_MPL_CONTENT_SyncStart(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_SyncStart)
    ATM_LOG_LOW_REPORT_0("Start");

    SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
    XSTATUS stat         = X_OK;

    /* need xcatalog lock at the caller */
    num_items_in_view = 0U;
    num_items_counter = 0U;

    stat = XCATALOG_GetNumItems (GetInfoPcatViewHandle, &num_items_in_view);

    ATM_XERR_CHECK_RAISE(stat == X_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

    ATM_LOG_MIL_1("Num of keep ADS in PCAT:[%d]", num_items_in_view);

    ATM_EXIT_POINT
        return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_SyncGetStoredContent(ATMLIB_CONTENT_ASSET_INFO * asset_info)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_SyncGetStoredContent)
        ATM_LOG_LOW_REPORT_0("Start");

    SYSTEM_STATUS status           = ATMLIB_MPL_CONTENT_STATUS_OK;
    XULONG ucrid                   = 0 ;
    XULONG current_status          = 0;
    XSTATUS stat                   = X_OK;
    XPROGHANDLE prog_handle ;

    if (num_items_counter >= num_items_in_view) {
        status = ATMLIB_MPL_CONTENT_STATUS_END_OF_LIST;
    }
    else if (num_items_counter < num_items_in_view ) {

        stat = XCATALOG_GetItem(GetInfoPcatViewHandle, &prog_handle, num_items_counter);
        ATM_XERR_CHECK_RAISE(stat == X_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

        stat = XCATALOG_GetPropNumber(GetInfoPcatViewHandle, prog_handle, E_XCATALOG_PROP_UCRID, &ucrid);
        ATM_XERR_CHECK_RAISE(stat == X_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

        asset_info->instance_id = (uint32_t)ucrid;

        stat = XCATALOG_GetPropNumber(GetInfoPcatViewHandle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS,(XULONG *) &current_status);
        if(current_status == E_XEVENT_STAT_RECORDED)
        {
            asset_info->asset_status = E_CONTENT_ASSET_STATUS_AVAILABLE;

#ifdef FEATURE_EMS_TEST_FRAME_WORK
            /*Set available asset info in EMS*/
            EMS_SRV_Set_AssetInfo(asset_info->instance_id,EMS_SRV_LDAI_ASSET_STATE_DOWNLOADED, asset_info->asset_status);
#endif
        }
        else
        {
            asset_info->asset_status = E_CONTENT_ASSET_STATUS_UNAVAILABLE;
#ifdef FEATURE_EMS_TEST_FRAME_WORK
            /*Set unavailable asset info in EMS*/
            EMS_SRV_Set_AssetInfo(asset_info->instance_id,EMS_SRV_LDAI_ASSET_STATE_UNKNOWN, asset_info->asset_status);
#endif

        }
        ATM_LOG_MIL_2("Stored Ad info UPID:[%ld] status:[%s]\n",asset_info->instance_id,((asset_info->asset_status==E_CONTENT_ASSET_STATUS_AVAILABLE)?"AVAILABLE":"NOT AVAILABLE"));
#ifdef ENABLE_DIAG_BDL_PROBE
        DIAG_LOG_BDL_PROBE_ASSET_AVAILABILITY(asset_info->instance_id,((asset_info->asset_status==E_CONTENT_ASSET_STATUS_AVAILABLE)?"Available":"Not Available"));
#endif /*ENABLE_DIAG_BDL_PROBE*/
        num_items_counter++;
    }
    ATM_EXIT_POINT
    return status;
}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_GetAdInfoByInstanceID(uint32_t     instance_id,
                                                       AD_CONTENT_INFO  *pAdInfo)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_GetAdInfoByInstanceID)

    ATM_LOG_LOW_REPORT_0("Start");
    SYSTEM_STATUS status    = ATMLIB_MPL_CONTENT_STATUS_OK;
    XULONG upid             = 0 ;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XSTATUS stat = XSTATUS_OK;
    xint64_t  pts_val;
    XULONG  prog_id = XPROGRAM_ID_ILLEGAL;


    XI64SetLong((XI64*)&pts_val,0,0);

    upid = instance_id;

    stat = XCATALOG_FindByUpid(GetInfoPcatViewHandle,&prog_handle,upid);
    ATM_XERR_CHECK_RAISE(stat == X_OK, status, ATMLIB_MPL_CONTENT_STATUS_NOT_FOUND);

    pAdInfo->nAdInstanceID = instance_id;

    stat = XCATALOG_GetPropXI64(GetInfoPcatViewHandle,prog_handle,E_XCATALOG_PROP_AD_INPTS,(XI64*)&pts_val);
    ATM_XERR_CHECK_RAISE(stat == X_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
    pAdInfo->nInPts = pts_val;

    XI64SetLong((XI64*)&pts_val,0,0);
    stat = XCATALOG_GetPropXI64(GetInfoPcatViewHandle,prog_handle,E_XCATALOG_PROP_AD_OUTPTS,(XI64*)&pts_val);
    ATM_XERR_CHECK_RAISE(stat == X_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
    pAdInfo->nOutPts = pts_val;

    XI64SetLong((XI64*)&pts_val,0,0);
    stat = XCATALOG_GetPropXI64(GetInfoPcatViewHandle,prog_handle,E_XCATALOG_PROP_AD_DURATION,(XI64*)&pts_val);
    ATM_XERR_CHECK_RAISE(stat == X_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
    pAdInfo->nDuration = (uint32_t)pts_val;


    stat = XCATALOG_GetPropNumber(GetInfoPcatViewHandle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
    ATM_XERR_CHECK_RAISE(stat == X_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

    if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_LOCAL,SYSTEMLOCATOR_TYPE_CATALOGUE_ITEM,&pAdInfo->hSystemLocator))
    {
        ATM_LOG_ERROR_0("SYSTEMLOCATOR_CreateEmpty failed");
        status = ATMLIB_MPL_CONTENT_STATUS_ERROR;
        GOTO_ATM_EXIT_LABEL;
    }

    if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty(pAdInfo->hSystemLocator,SYSTEMLOCATOR_PROPID_I_ITEM_ID,prog_id))
    {
        ATM_LOG_ERROR_0("SYSTEMLOCATOR_SetIntegerProperty failed");
        status = ATMLIB_MPL_CONTENT_STATUS_ERROR;
        GOTO_ATM_EXIT_LABEL;
    }
    ATM_LOG_LOW_REPORT_2("Program id filled into hSystemLocator = %d ,status %d ",prog_id,status);
    ATM_LOG_MIL_5("Ad info prog_id:[%d] UPID:[%ld] InPts:[%lld] OutPts:[%lld] Duration:[%ld]",prog_id,pAdInfo->nAdInstanceID,pAdInfo->nInPts,pAdInfo->nOutPts,pAdInfo->nDuration);

    ATM_EXIT_POINT
    return status;
}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_DeleteAsset(uint32_t instance_id)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_DeleteAsset)
        ATM_LOG_LOW_REPORT_0("Start");

    SYSTEM_STATUS status    = ATMLIB_MPL_CONTENT_STATUS_OK;
    XULONG upid             = 0 ;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XSTATUS stat = XSTATUS_OK;

    upid = instance_id;

    stat = XCATALOG_FindByUpid(SyncDelPcatViewHandle,&prog_handle,upid);
    ATM_XERR_CHECK_RAISE((stat ==  XSTATUS_OK), status, ATMLIB_MPL_CONTENT_STATUS_NOT_FOUND);

    stat = XCATALOG_SetPropBool(SyncDelPcatViewHandle,prog_handle,E_XCATALOG_PROP_KEEP,XFALSE);
    ATM_XERR_CHECK_RAISE((stat ==  XSTATUS_OK), status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

    ATM_EXIT_POINT
    return status;


}
SYSTEM_STATUS ATMLIB_MPL_CONTENT_XCATALOG_Lock(void)
{

    XSTATUS stat;
    SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;

    stat = XCATALOG_Lock(SyncDelPcatViewHandle);
    status = (stat == XSTATUS_OK)? ATMLIB_MPL_CONTENT_STATUS_OK:ATMLIB_MPL_CONTENT_STATUS_ERROR;

    return status;

}
SYSTEM_STATUS ATMLIB_MPL_CONTENT_XCATALOG_UnLock(void)
{

    XSTATUS stat;
    SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;

    stat = XCATALOG_Unlock(SyncDelPcatViewHandle);
    status = (stat ==  XSTATUS_OK)? ATMLIB_MPL_CONTENT_STATUS_OK:ATMLIB_MPL_CONTENT_STATUS_ERROR;

    return status;

}
