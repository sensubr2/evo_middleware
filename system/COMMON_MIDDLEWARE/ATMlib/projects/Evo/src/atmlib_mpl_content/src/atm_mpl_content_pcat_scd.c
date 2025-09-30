/*****************************************************************************
*  Copyright (c) 2001  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DAI
*  Task/Module Name    :  ATM: API
*  File Name           :  atm_mpl_content_scd.c
*  Author              :  Abiyuth
*  Originated          :  22/01/21
*
*  Description         :  API function to handle DB notifications
*
******************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* project include files */
#include "atm_debug.h"
#include "atmlib_mpl_content.h"
#ifdef ENABLE_DIAG_BDL_PROBE
#include "diag_bdl_probe.h"
#endif /*ENABLE_DIAG_BDL_PROBE*/

/* Xtv related header files */
#include "content_pcat.h"

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_asset_state_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

#include "dai-acm-api.h"
#include "dai-daidb-api.h"
#include "dai-config.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

#define XTV_ATM_CATALOG_BDL             "atm_bdl_catalog"
#define ATM_KEEP_DYNAMIC_ADS            "dynamic_ads"

#define ATM_CONTENT_PCAT_MEM_API_FreeStatic DAI_MEMMAN_API_FreeStatic
#define ATM_CONTENT_PCAT_MEM_API_AllocStatic DAI_MEMMAN_API_AllocStatic

typedef int errno_t;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
DAIDB_DB_DATA **sync_daidb_record = NULL;

/* This variable used to synchronize PCAT with CMP DB. */
int32_t num_items_in_view;
uint32_t num_items_counter;

/*********************** API functions ***********************/
/*****************************************************************************/
/*===========================================================================*/
DAI_SYSTEM_STATUS ATMLIB_MPL_CONTENT_PCAT_Init(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_PCAT_Init)
    ATM_LOG_LOW_REPORT_0("Start");
    DAI_SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;

    ATM_LOG_FN_EXIT(status);
    return status;
}
/*===========================================================================*/
DAI_SYSTEM_STATUS ATMLIB_MPL_CONTENT_PCAT_Term(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_PCAT_Term)
    ATM_LOG_LOW_REPORT_0("Start");

    DAI_SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;

    ATM_LOG_FN_EXIT(status);
    return status;
}

DAI_SYSTEM_STATUS ATMLIB_MPL_CONTENT_SyncStart(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_SyncStart)
    ATM_LOG_LOW_REPORT_0("Start");
    DAIDB_DB_DATA daidb_output_record[DAIDB_MAX_OUTPUT_ROWS];
    DAI_SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
    DAI_DAIDB_STATUS stat = DAI_DAIDB_STATUS_FAILURE;
    uint8_t loop_count = 0;
    errno_t rc;

    num_items_in_view = 0U;
    num_items_counter = 0U;

    stat = DAI_DAIDB_API_SelectRecordBasedOnKeepFlagStatus (DAIDB_DB_NAME_DAIDB,TRUE, daidb_output_record, &num_items_in_view);
    ATM_XERR_CHECK_RAISE((stat == DAI_DAIDB_STATUS_OK ||stat == DAI_DAIDB_STATUS_NO_RESULTS), status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

    ATM_LOG_MIL_1("[PCAT]Num of keep ADS:%d",num_items_in_view);

    if((stat ==DAI_DAIDB_STATUS_OK) && (num_items_in_view > 0))
    {
        sync_daidb_record = ATM_CONTENT_PCAT_MEM_API_AllocStatic(sizeof(DAIDB_DB_DATA*) * num_items_in_view);
        ATM_XERR_GO_STR((NULL != sync_daidb_record),"MEMORY ALLOCATION FALIED", ATMLIB_MPL_CONTENT_STATUS_ERROR);

        for(loop_count=0;loop_count < num_items_in_view;loop_count++)
        {
            sync_daidb_record[loop_count] = ATM_CONTENT_PCAT_MEM_API_AllocStatic(sizeof(DAIDB_DB_DATA));
            ATM_XERR_GO_STR((NULL != sync_daidb_record[loop_count]),"MEMORY ALLOCATION FALIED", ATMLIB_MPL_CONTENT_STATUS_ERROR);

            rc = memcpy_s((void*)sync_daidb_record[loop_count],sizeof(DAIDB_DB_DATA),(void*)&daidb_output_record[num_items_in_view],sizeof(DAIDB_DB_DATA));
            ATM_XERR_GO(rc == EOK);
        }
    }
    ATM_EXIT_POINT
    return status;
}

/*===========================================================================*/
DAI_SYSTEM_STATUS ATMLIB_MPL_CONTENT_SyncGetStoredContent(ATMLIB_CONTENT_ASSET_INFO * asset_info)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_SyncGetStoredContent)
    ATM_LOG_LOW_REPORT_0("Start");

    DAI_SYSTEM_STATUS status           = ATMLIB_MPL_CONTENT_STATUS_OK;
    uint8_t loop_count = 0;

    if (num_items_counter >= num_items_in_view) {
        if(sync_daidb_record != NULL)
        {
            for(loop_count=0;loop_count < num_items_in_view;loop_count++)
            {
                if(sync_daidb_record[loop_count] != NULL)
                {
                    status = ATM_CONTENT_PCAT_MEM_API_FreeStatic((void*)sync_daidb_record[loop_count]);
                    ATM_XERR_GO_STR(DAI_SYSTEM_STATUS_IS_OK(status), "status", status);
                    sync_daidb_record[loop_count] = NULL;
                }
            }
            status = ATM_CONTENT_PCAT_MEM_API_FreeStatic((void*)sync_daidb_record);
            ATM_XERR_GO_STR(DAI_SYSTEM_STATUS_IS_OK(status), "status", status);
            sync_daidb_record = NULL;
        }
        status = ATMLIB_MPL_CONTENT_STATUS_END_OF_LIST;
    }
    else if (num_items_counter < num_items_in_view ) {

        asset_info->instance_id = (uint32_t)sync_daidb_record[num_items_counter]->upid;

        if(sync_daidb_record[num_items_counter]->content_status == E_ACM_CONTENT_DOWNLOADED)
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
        ATM_LOG_MIL_2("[PCAT][STORED] upid:%ld, status:%s",asset_info->instance_id,((asset_info->asset_status==E_CONTENT_ASSET_STATUS_AVAILABLE)?"AVAILABLE":"NOT AVAILABLE"));
#ifdef ENABLE_DIAG_BDL_PROBE
        DIAG_LOG_BDL_PROBE_ASSET_AVAILABILITY(asset_info->instance_id,((asset_info->asset_status==E_CONTENT_ASSET_STATUS_AVAILABLE)?"Available":"Not Available"));
#endif /*ENABLE_DIAG_BDL_PROBE*/
        num_items_counter++;
    }
    ATM_EXIT_POINT
    return status;
}
/*===========================================================================*/
DAI_SYSTEM_STATUS ATMLIB_MPL_CONTENT_GetAdInfoByInstanceID(uint32_t     instance_id,
                                                       AD_CONTENT_INFO  *pAdInfo)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_GetAdInfoByInstanceID)

    ATM_LOG_LOW_REPORT_0("Start");
    DAI_SYSTEM_STATUS status    = ATMLIB_MPL_CONTENT_STATUS_OK;
    DAIDB_DB_DATA daidb_record = {0};
    uint32_t upid             = 0 ;

    upid = instance_id;

    DAI_DAIDB_API_SelectRecordBasedOnUPID(DAIDB_DB_NAME_DAIDB,upid , &daidb_record);

    pAdInfo->nAdInstanceID = instance_id;
    pAdInfo->nInPts = (xint64_t)daidb_record.in_pts_value;
    pAdInfo->nOutPts = (xint64_t)daidb_record.out_pts_value;
    pAdInfo->nDuration = daidb_record.duration;

    if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_LOCAL,SYSTEMLOCATOR_TYPE_CATALOGUE_ITEM,&pAdInfo->hSystemLocator))
    {
        ATM_LOG_ERROR_0("SYSTEMLOCATOR_CreateEmpty failed");
        status = ATMLIB_MPL_CONTENT_STATUS_ERROR;
        GOTO_ATM_EXIT_LABEL;
    }
    /*In case of using dai-sdk, records are stored in DAIDB instead of XCATALOG. Also there is no use of prog_id.
    So encode the instance_id with system locator for dai-sdk based systems.*/
    if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_SetIntegerProperty(pAdInfo->hSystemLocator,SYSTEMLOCATOR_PROPID_I_ITEM_ID,instance_id))
    {
        ATM_LOG_ERROR_0("SYSTEMLOCATOR_SetIntegerProperty failed");
        status = ATMLIB_MPL_CONTENT_STATUS_ERROR;
        GOTO_ATM_EXIT_LABEL;
    }

    ATM_LOG_LOW_REPORT_1("Program id filled into ,status %d ",status);
    ATM_LOG_MIL_4("[PCAT][AD INFO] upid:%ld, inPts:%lld, outPts:%lld, duration:%ld",pAdInfo->nAdInstanceID,pAdInfo->nInPts,pAdInfo->nOutPts,pAdInfo->nDuration);

    ATM_EXIT_POINT
    return status;
}
/*===========================================================================*/
DAI_SYSTEM_STATUS ATMLIB_MPL_CONTENT_DeleteAsset(uint32_t instance_id)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_DeleteAsset)
        ATM_LOG_LOW_REPORT_0("Start");

    DAI_SYSTEM_STATUS status    = ATMLIB_MPL_CONTENT_STATUS_OK;
    DAI_DAIDB_STATUS stat       = DAI_DAIDB_STATUS_FAILURE;
    uint32_t upid             = 0 ;

    upid = instance_id;

    stat =DAI_DAIDB_API_UpdatePropertyInDB(DAIDB_DB_NAME_DAIDB , upid, DAIDB_PROPERTY_KEEP_FLAG_STATUS,FALSE);
    ATM_XERR_CHECK_RAISE((stat ==  DAI_DAIDB_STATUS_OK), status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

    ATM_EXIT_POINT
    return status;


}
DAI_SYSTEM_STATUS ATMLIB_MPL_CONTENT_XCATALOG_Lock(void)
{

    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_XCATALOG_Lock)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CONTENT_STATUS_OK;

}
DAI_SYSTEM_STATUS ATMLIB_MPL_CONTENT_XCATALOG_UnLock(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_XCATALOG_UnLock)
    ATM_LOG_LOW_REPORT_0("Start");

    return ATMLIB_MPL_CONTENT_STATUS_OK;
}
