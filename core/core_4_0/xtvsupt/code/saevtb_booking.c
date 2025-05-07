/*****************************************************************************
 *  Copyright (c) 2020  : Synamedia
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia . without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name            : core
 *  Task/Module Name        : saevtb Booking
 *  File Name               : saevtb_booking.c
 *  Author                  : Suresh Kumar
 *  Creation Date           : Mar 23 2020
 *
 *  Description             : responsible for handling the booking requests coming from ATM
 *
 *
 ******************************************************************************
 *
 *  Modification History
 *  --------------------
 *
 *  $Revision:   1.2  $$Author:   sthinaka  $$Date:   Mar 23 2020 135:10:00  $
 *
 ******************************************************************************/
#include <string.h>
#include "type.h"
#include "ucos.h" 
#include "xtvtypes.h"
/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apirtc.h"

#include "systemconfig_common.h"
#include "systemconfig.h"

#include "tv_core.h"
#include "rtc.h"
#include "cmi_cmm.h"        /* Compact memory manager */
#include "crcommon.h"       /* Common CRID resolver routines */
#include "crmatch.h"          /* CRID match store */
#include "xpush_types.h"     /* Needed by crievent.h ... */
#include "cridres.h"            /* ... and also needed by crievent.h, which is ... */
#include "crievent.h"           /* ... needed by cridsrs.h */
#include "cridsrs.h"             /* CRID Search store */
#include "crtimes.h"
#include "x37_ctlg.h"
#include "x37_ctlg_proj.h"

#include "saevtb_sqlite.h"
#include "saevtb_booking.h"
#include "asp_init.h"
#include "asp_cfg.h"
/* Intermodule includes */
#include "coredbg.h"

#ifdef ENABLE_DIAG_BDL_PROBE
#include "diag_bdl_probe.h"
#endif /*ENABLE_DIAG_BDL_PROBE*/

/* catalog view to read BDL assets properties */
#define XTV_CATALOG_BDL_TEMP_BOOKLIST             "templist_bdl_catalog"

/* catalog view handle */
static XCATHANDLE XcatSyncViewHandle = XCATHANDLE_ILLEGAL;

static OS_EVENT*    f_saevtb_booking_sem;           /* Semaphore to protect saevtb booking */
static SAEVTB_ASSET_ACQUISITION_ASSET_DATA_ENTRY *f_assetDataEntry;
static uint32_t f_numberAssets;
static uint32_t f_maxNumberAssets;
static uint32_t *f_upids_with_keep_flag_updated;
static uint32_t f_keep_flag_updated_count;

/******************************************************************************
 * Private function declaration
 ******************************************************************************/
static BOOLEAN AssetAcquisition_IsEnabled(void);
static void AssetAcquisition_FindAssetData(uint32_t upid, BOOLEAN *objectFound);
static ASSET_ACQUISTION_STATUS AssetAcquisition_AddAssetData(uint32_t upid, SAEVTB_ASSET_ACQUISITION_ASSET_DATA *assetData);
static ASSET_ACQUISTION_STATUS AssetAcquisition_DeleteAssetData(uint32_t upid);
static ASSET_ACQUISTION_STATUS AssetAcquisition_InitWithXcatEntries(void);
static ASSET_ACQUISTION_STATUS AssetAcquisition_AddAssetDataFromCatalog(uint32_t upid, uint32_t evt_stat);
static ASSET_ACQUISTION_STATUS AssetAcquisition_RebookValidAssetDataFromCatalog(uint32_t *upids, uint32_t numberUpids);

/******************************************************************************
 * Public function definitions
 ******************************************************************************/

/*******************************************************************************
 *
 *  Function Name     : AssetAcquisition_IsEnabled
 *  Description          : Returns the Asset Acquisition Enabled status
 *  Parameters          : void
                               : 
 *  Returns               : Status TRUE / FALSE
 ******************************************************************************/
static BOOLEAN AssetAcquisition_IsEnabled(void)
{
    uint32_t maxAssets = 0;
    BOOLEAN enable = FALSE;

    maxAssets = MAX_BDL_ASSET_ACQUISITION_LIST_SIZE;
    f_assetDataEntry = (SAEVTB_ASSET_ACQUISITION_ASSET_DATA_ENTRY *)APIMalloc((sizeof(SAEVTB_ASSET_ACQUISITION_ASSET_DATA_ENTRY) * maxAssets));
	
    if (maxAssets != 0 && f_assetDataEntry != NULL)
    {
        f_maxNumberAssets = maxAssets;
        enable = TRUE;
    }

    return enable;
}

/*******************************************************************************
 *
 *  Function Name     : Saevtb_AssetAcquisition_Init
 *  Description          : Initialize the Asset Acquisition
 *  Parameters          : void
                               : 
 *  Returns               : Status ASSET_ACQUISTION_STATUS_OK /ASSET_ACQUISTION_STATUS_NOT_OK
 ******************************************************************************/
ASSET_ACQUISTION_STATUS Saevtb_AssetAcquisition_Init(void)
{
    ASSET_ACQUISTION_STATUS status = ASSET_ACQUISTION_STATUS_OK;

    if (FALSE == AssetAcquisition_IsEnabled())
    {
        SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Saevtb_AssetAcquisition_Init","Asset acquisition disabled"));
        status = ASSET_ACQUISTION_STATUS_NOT_OK;
    }
    else
    {
        /* Create the saevtb booking semaphore */
        f_saevtb_booking_sem = OSSemCreate(1);

        f_numberAssets = 0;
        memset(f_assetDataEntry, 0, (sizeof(SAEVTB_ASSET_ACQUISITION_ASSET_DATA_ENTRY) * f_maxNumberAssets));

        /* On bootup, sync with catalog entries for BDL events. Initialize Temporary List with these catalog entries */
        status = AssetAcquisition_InitWithXcatEntries();
    }
        
    return status;
}

/*******************************************************************************
 *
 *  Function Name     : AssetAcquisition_AddAssetDataFromCatalog
 *  Description       : on bootup, initilize the Temporary List with BDL events found in catalog.
 *  Parameters        : IN - upid, IN - evt_stat
 *  Returns           : ASSET_ACQUISTION_STATUS
 ******************************************************************************/
static ASSET_ACQUISTION_STATUS AssetAcquisition_AddAssetDataFromCatalog(uint32_t upid, uint32_t evt_stat)
{
    ASSET_ACQUISTION_STATUS status = ASSET_ACQUISTION_STATUS_OK;
    SAEVTB_ASSET_ACQUISITION_ASSET_DATA newAssetData;

    /* Setup new asset data for processing. */
    newAssetData.assetState = SAEVTB_ASSET_ACQUISITION_ASSET_STATE_NOT_BOOKED;
    newAssetData.requestState = SAEVTB_ASSET_ACQUISITION_REQUEST_STATE_REQUESTING;

    /* catalog items can be either booked, recorded or failed recordings */
    if (evt_stat == E_XEVENT_STAT_RECORD ||
         evt_stat == E_XEVENT_STAT_RECORDING ||
         evt_stat == E_XEVENT_STAT_PARTIAL_RECORDING)
    {
        newAssetData.assetState = SAEVTB_ASSET_ACQUISITION_ASSET_STATE_BOOKED;
    }
    else if (evt_stat == E_XEVENT_STAT_FAILED_RECORDING ||
                 evt_stat == E_XEVENT_STAT_PARTIAL_RECORDED ||
                 evt_stat == E_XEVENT_STAT_SUSPENDED_RECORDING )
    {
        newAssetData.assetState = SAEVTB_ASSET_ACQUISITION_ASSET_STATE_RECORDING_FAILED;
    }
    else if (evt_stat == E_XEVENT_STAT_RECORDED)
    {
        newAssetData.assetState = SAEVTB_ASSET_ACQUISITION_ASSET_STATE_RECORDED;
    }
    else
    {
        /* failed state is set by default to all other unhandled event states */
        newAssetData.assetState = SAEVTB_ASSET_ACQUISITION_ASSET_STATE_RECORDING_FAILED;
        SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_AddAssetDataFromCatalog", "evt_stat - %d is not handled. Setting it to Failed state by default.", evt_stat));
    }

    /* Add to booking temporary list if the item is not recorded */
    if (newAssetData.assetState !=  SAEVTB_ASSET_ACQUISITION_ASSET_STATE_RECORDED)
    {
        if (AssetAcquisition_AddAssetData(upid, &newAssetData) != ASSET_ACQUISTION_STATUS_OK)
        {
            SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_AddAssetDataFromCatalog", "Failed to add asset data for UPID - %d. Max Limit reached", upid));
            status = ASSET_ACQUISTION_STATUS_MAX_ASSETS;
        }
        else
        {
            SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_AddAssetDataFromCatalog", "UPID - %d added to the temporary list", upid));
            status = ASSET_ACQUISTION_STATUS_OK;
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name     : AssetAcquisition_InitWithXcatEntries
 *  Description       : Initialize the Temporary List with Xcat entries on bootup
 *  Parameters        : void
 *  Returns           : ASSET_ACQUISTION_STATUS
 ******************************************************************************/
static ASSET_ACQUISTION_STATUS AssetAcquisition_InitWithXcatEntries(void)
{
    ASSET_ACQUISTION_STATUS status = ASSET_ACQUISTION_STATUS_OK;
    XCATHANDLE cat_handle;
    XPROGHANDLE prog_handle;
    XSTATUS stat=X_OK;
    XSTATUS cat_lock_stat=X_ERROR;
    XULONG num = 0;
    XULONG i = 0;
    XULONG evt_stat = 0;
    XULONG upid = 0;

    stat = XCATALOG_Open(&XcatSyncViewHandle, (const XUCHAR *)XTV_CATALOG_BDL_TEMP_BOOKLIST);
    if (stat == X_OK){
        stat = XCATALOG_FilterSortType (XcatSyncViewHandle ,E_XFILTER_AD_ASSET_KEEP,E_XSORT_NONE);
        if (stat == X_OK){
            cat_handle=XcatSyncViewHandle;

            /*lock catalog */
            if (stat==X_OK){
                cat_lock_stat=XCATALOG_Lock (cat_handle);
            }
            if ((cat_lock_stat !=X_OK)&&(stat==X_OK)){
                stat=cat_lock_stat;
            }

            /*num items*/
            if (stat==X_OK){
                stat=XCATALOG_GetNumItems (cat_handle, &num);
            }
            SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_InitWithXcatEntries","Catalog Num Entries = %d\n", num));

            for (i=0;i<num;i++){
                /*get catalog item*/
                if (stat==X_OK){
                    stat=XCATALOG_GetItem (cat_handle,&prog_handle,i);
                }
                if (stat == X_OK){
                    stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_UCRID, &upid);
                    if (stat == X_OK){
                        stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS, &evt_stat);
                        if (stat ==X_OK){
                            if (evt_stat == E_XEVENT_STAT_FAILED_RECORDING){
                                stat = XCATALOG_CommitDeleteItem (cat_handle, prog_handle);
                                if (stat == X_OK){
                                    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_InitWithXcatEntries","Event with upid = %d is deleted from Catalog", upid));
                                }
                            }
                            status = AssetAcquisition_AddAssetDataFromCatalog(upid, evt_stat);
                            if (status == ASSET_ACQUISTION_STATUS_OK){
                                SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_InitWithXcatEntries","num_bdl = %d, upid = %d, evt_stat = %d\n", i, upid, evt_stat));
                            }
                            else{
                                SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_InitWithXcatEntries"," AssetAcquisition_AddAssetDataFromCatalog() Failed"));
                                break;
                            }
                        }
                    }
                }
            }

            /*unlock catalog */
            if (cat_lock_stat==X_OK){
               cat_lock_stat=XCATALOG_Unlock (cat_handle);
            }
            if ((cat_lock_stat !=X_OK)&&(stat==X_OK)){
                stat=cat_lock_stat;
            }
        }
    }

    if (XcatSyncViewHandle != XCATHANDLE_ILLEGAL)
        stat = XCATALOG_Close(XcatSyncViewHandle);

    return ((stat == X_OK && status == ASSET_ACQUISTION_STATUS_OK) ? ASSET_ACQUISTION_STATUS_OK : ASSET_ACQUISTION_STATUS_NOT_OK);

}

/*******************************************************************************
 *
 *  Function Name     : AssetAcquisition_RebookValidAssetDataFromCatalog
 *  Description       : Checks if a valid Asset for booking present in Catalog.
 *  Parameters        : [IN]:*upids : upids to process
 *                    : [IN]:numberUpids : number of upids
 *  Returns           : Status ASSET_ACQUISTION_STATUS_OK /ASSET_ACQUISTION_STATUS_NOT_OK
 ******************************************************************************/
static ASSET_ACQUISTION_STATUS AssetAcquisition_RebookValidAssetDataFromCatalog(uint32_t *upids, uint32_t numberUpids)
{
    ASSET_ACQUISTION_STATUS status = ASSET_ACQUISTION_STATUS_OK;
    SAEVTB_ASSET_ACQUISITION_ASSET_DATA newAssetData;
    XCATHANDLE cat_handle;
    XPROGHANDLE prog_handle;
    XSTATUS stat=X_OK;
    XSTATUS cat_lock_stat=X_ERROR;
    XULONG i = 0;
    XULONG evt_stat = 0;
    XULONG matching_upid_count = 0;
    XBOOL is_keep = XFALSE;
    BOOLEAN foundAssetData = FALSE;

    f_keep_flag_updated_count = 0;
    f_upids_with_keep_flag_updated = (uint32_t*)APIMalloc(sizeof(uint32_t)*numberUpids);

    stat = XCATALOG_Open(&XcatSyncViewHandle, (const XUCHAR *)XTV_CATALOG_BDL_TEMP_BOOKLIST);
    if (stat == X_OK){
        stat = XCATALOG_FilterSortType (XcatSyncViewHandle ,E_XFILTER_AD_ASSET,E_XSORT_NONE);
        if (stat == X_OK){
            cat_handle=XcatSyncViewHandle;

            /*lock catalog */
            if (stat==X_OK){
                cat_lock_stat=XCATALOG_Lock (cat_handle);
            }
            if ((cat_lock_stat !=X_OK)&&(stat==X_OK)){
                stat=cat_lock_stat;
            }

            SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_RebookValidAssetDataFromCatalog","Numberof Upids Requested = %d\n", numberUpids));

            for (i=0;i<numberUpids;i++){
                /* find matching upid */
                stat=XCATALOG_FindByUpid (cat_handle,&prog_handle,upids[i]);
                if (stat == X_OK){
                    matching_upid_count++;
                    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_RebookValidAssetDataFromCatalog","Requested UPID matches in Catalog. upid = %d", upids[i]));
                    stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS, &evt_stat);
                    if (stat ==X_OK){
                        stat = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_KEEP,&is_keep);
                        SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_RebookValidAssetDataFromCatalog","upid = %d, evt_stat = %d", upids[i], evt_stat));
                        if (stat ==X_OK){
                            if (is_keep == XFALSE){
                                is_keep = XTRUE; /* reset the keep flag to TRUE */
                                stat = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_KEEP, is_keep);
                                if (stat ==X_OK){
                                    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_RebookValidAssetDataFromCatalog","Keep flag updated for upid = %d", upids[i]));
                                    if (evt_stat == E_XEVENT_STAT_RECORDED){
                                        f_upids_with_keep_flag_updated[f_keep_flag_updated_count++] =  upids[i];
                                        SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_RebookValidAssetDataFromCatalog","f_upids_with_keep_flag_updated[%d] = %d", f_keep_flag_updated_count, upids[i]));
                                    }
                                }
                            }
                            /* update the temporory booking list asset state for suspended recordings and failed recordings */
                            if (evt_stat == E_XEVENT_STAT_SUSPENDED_RECORDING || evt_stat == E_XEVENT_STAT_FAILED_RECORDING ){
                                if (evt_stat == E_XEVENT_STAT_FAILED_RECORDING ){
                                    stat = XCATALOG_CommitDeleteItem (cat_handle, prog_handle);
                                    if (stat == X_OK){
                                        SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_RebookValidAssetDataFromCatalog","Event with upid = %d is deleted from Catalog", upids[i]));
                                    }
                                }
                                /* Setup new asset data for processing. */
                                newAssetData.assetState = SAEVTB_ASSET_ACQUISITION_ASSET_STATE_RECORDING_FAILED;
                                newAssetData.requestState = SAEVTB_ASSET_ACQUISITION_REQUEST_STATE_REQUESTING;

                                AssetAcquisition_FindAssetData(upids[i], &foundAssetData);
                                if (foundAssetData == TRUE)
                                {
                                    /* Updating the asset state as UPID is already present in Temporary List */
                                    status = Saevtb_AssetAcquisition_UpdateAssetState(upids[i], newAssetData.assetState);
                                    if (status != ASSET_ACQUISTION_STATUS_OK)
                                    {
                                        SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_RebookValidAssetDataFromCatalog", "Failed to update the asset state for UPID - %d", upids[i]));
                                    }
                                }
                                else
                                {
                                    /* adding it to Temporary List */
                                    if (AssetAcquisition_AddAssetData(upids[i], &newAssetData) != ASSET_ACQUISTION_STATUS_OK)
                                    {
                                        SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_RebookValidAssetDataFromCatalog", "Failed to add asset data for UPID 0x%X. Max Limit reached", upids[i]));
                                        status = ASSET_ACQUISTION_STATUS_MAX_ASSETS;
                                        break;
                                    }
                                    else
                                    {
                                        SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_RebookValidAssetDataFromCatalog", "UPID - %d added to the temporary list", upids[i]));
                                        status = ASSET_ACQUISTION_STATUS_OK;
                                    }
                                }

                            }
                            else
                            {
                                SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_RebookValidAssetDataFromCatalog", "Matching UPID - %d is not valid for Rebooking", upids[i]));
                            }
                        }
                    }
                }
                else
                {
                    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_RebookValidAssetDataFromCatalog","Requested UPID doesn't match in Catalog. upid = %d", upids[i]));
                }
            }

            /*unlock catalog */
            if (cat_lock_stat==X_OK){
               cat_lock_stat=XCATALOG_Unlock (cat_handle);
            }
            if ((cat_lock_stat !=X_OK)&&(stat==X_OK)){
                stat=cat_lock_stat;
            }
        }
    }

    if (XcatSyncViewHandle != XCATHANDLE_ILLEGAL)
        stat = XCATALOG_Close(XcatSyncViewHandle);

    if (stat != X_OK)
        SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_RebookValidAssetDataFromCatalog","stat = %d", stat));

    if (matching_upid_count == 0){
        status = ASSET_ACQUISTION_STATUS_OK;
        SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_RebookValidAssetDataFromCatalog","matching_upid_count = %d", matching_upid_count));
    }

    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_RebookValidAssetDataFromCatalog","status = %d", status));
    return status;
}

 /*******************************************************************************
 *
 *  Function Name     : AssetAcquisition_FindAssetData
 *  Description       : Finds the asset data based on the UPID passed.
 *  Parameters        : [IN]:upid : upid to process
                             : [out]: objectFound: Set to true if the asset data is found
 *  Returns           : void
 ******************************************************************************/
static void AssetAcquisition_FindAssetData(uint32_t upid, BOOLEAN *objectFound)
{
    uint32_t i;
    uint8_t semaphore_error = 0;

    /* Obtain the saevtb booking semaphore */
    OSSemPend(f_saevtb_booking_sem, OS_NO_TIMEOUT, &semaphore_error);

    *objectFound = FALSE;

    for (i = 0U; i < f_numberAssets; i++)
    {
        if (upid == f_assetDataEntry[i].upid)
        {
            *objectFound = TRUE;
            break;
        }
    }

    /* Release the semaphore */
    OSSemPost(f_saevtb_booking_sem);

}

 /*******************************************************************************
 *
 *  Function Name     : AssetAcquisition_AddAssetData
 *  Description       : Add asset data based on the UPID passed.
 *  Parameters        : [IN]:upid : upid to process
 *                          : [IN]: assetData : asset data
 *  Returns           : Status ASSET_ACQUISTION_STATUS_OK /ASSET_ACQUISTION_STATUS_NOT_OK
 ******************************************************************************/
static ASSET_ACQUISTION_STATUS AssetAcquisition_AddAssetData(uint32_t upid, SAEVTB_ASSET_ACQUISITION_ASSET_DATA *assetData)
{
    ASSET_ACQUISTION_STATUS status = ASSET_ACQUISTION_STATUS_OK;
    uint8_t semaphore_error = 0;

    /* Obtain the saevtb booking semaphore */
    OSSemPend(f_saevtb_booking_sem, OS_NO_TIMEOUT, &semaphore_error);

    if (f_numberAssets < f_maxNumberAssets)
    {
        f_assetDataEntry[f_numberAssets].upid = upid;
        (void)memcpy(&f_assetDataEntry[f_numberAssets].assetData, assetData, sizeof(SAEVTB_ASSET_ACQUISITION_ASSET_DATA));
        f_numberAssets++;
    }
    else
    {
        SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_AddAssetData","Too many assets. Maximum is %d", f_maxNumberAssets));
        status = ASSET_ACQUISTION_STATUS_MAX_ASSETS;
    }

    /* Release the semaphore */
    OSSemPost(f_saevtb_booking_sem);

    return status;
}

/*******************************************************************************
 *
 *  Function Name     : AssetAcquisition_DeleteAssetData
 *  Description          : Delete asset data based on the UPID passed.
 *  Parameters          : [IN]:upid : upid to process
 *                            : 
 *  Returns               : Status ASSET_ACQUISTION_STATUS_OK /ASSET_ACQUISTION_STATUS_NOT_FOUND
 ******************************************************************************/
static ASSET_ACQUISTION_STATUS AssetAcquisition_DeleteAssetData(uint32_t upid)
{
    ASSET_ACQUISTION_STATUS status = ASSET_ACQUISTION_STATUS_OK;
    uint32_t i;
    uint8_t semaphore_error = 0;

    /* Obtain the saevtb booking semaphore */
    OSSemPend(f_saevtb_booking_sem, OS_NO_TIMEOUT, &semaphore_error);

    for (i = 0U; i < f_numberAssets; i++)
    {
        if (upid == f_assetDataEntry[i].upid)
        {
            SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_DeleteAssetData","UPID - %d at position - %d is deleted", upid, i+1));
         status = ASSET_ACQUISTION_STATUS_OK;

            /* Overwrite the matching asset data entry with the last one (if any). */
            f_numberAssets--;
            if (i != f_numberAssets)
            {
                (void)memcpy(&f_assetDataEntry[i], &f_assetDataEntry[f_numberAssets], sizeof(SAEVTB_ASSET_ACQUISITION_ASSET_DATA_ENTRY));
            }
            break;
        }
     else
     {
         status = ASSET_ACQUISTION_STATUS_NOT_FOUND;
         SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AssetAcquisition_DeleteAssetData", "UPID Not Matching .. Delete Unsuccessful"));
     }
        
    }

    /* Release the semaphore */
    OSSemPost(f_saevtb_booking_sem);

    return status;
}

/*******************************************************************************
 *
 *  Function Name   : AssetAcquisition_PrintAssetData
 *  Description        : Prints the contents asset data
 *  Parameters       :
 *                          : 
 *  Returns             : void
 ******************************************************************************/
static void AssetAcquisition_PrintAssetData(void)
{
    uint32_t i=0;

    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Saevtb_AssetAcquisition_Request", "--------------- Contents of Temporary List ---------------")); 

    for (i = 0; i < f_numberAssets; i++)
    {
        SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Saevtb_AssetAcquisition_Request", "UPID[%d] = %d, assetState = %d, requestState = %d", i, f_assetDataEntry[i].upid, 
            f_assetDataEntry[i].assetData.assetState, f_assetDataEntry[i].assetData.requestState));
    }
}

/*******************************************************************************
 *
 *  Function Name     : Saevtb_AssetAcquisition_GetTempListSize
 *  Description       : returns the size of temporary list
 *  Parameters        :
 *  Returns           : TempList_size
 ******************************************************************************/
uint32_t Saevtb_AssetAcquisition_GetTempListSize(void)
{
    return f_numberAssets;
}

 /*******************************************************************************
 *
 *  Function Name     : Saevtb_AssetAcquisition_GetUpidList
 *  Description       : gets only the upid list from temporary list
 *  Parameters        :
 *  Returns           :  list_size
 ******************************************************************************/
uint32_t Saevtb_AssetAcquisition_GetUpidList(uint32_t *upid_list)
{
    uint32_t i=0;
    uint32_t size = 0;
    uint8_t semaphore_error = 0;

    /* Obtain the saevtb booking semaphore */
    OSSemPend(f_saevtb_booking_sem, OS_NO_TIMEOUT, &semaphore_error);

    for (i = 0; i < f_numberAssets; i++)
    {
        if (f_assetDataEntry[i].assetData.assetState == SAEVTB_ASSET_ACQUISITION_ASSET_STATE_NOT_BOOKED ||
	      f_assetDataEntry[i].assetData.assetState == SAEVTB_ASSET_ACQUISITION_ASSET_STATE_RECORDING_FAILED)
        {
            upid_list[size] = f_assetDataEntry[i].upid;
            SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Saevtb_AssetAcquisition_GetUpidList", " upid_list[%d] = %d assetState = %d", size, upid_list[size], f_assetDataEntry[i].assetData.assetState));
            size++;
        }
    }

    /* Release the semaphore */
    OSSemPost(f_saevtb_booking_sem);

    return size;
}

/*******************************************************************************
 *
 *  Function Name     : Saevtb_AssetAcquisition_Request
 *  Description       : Stores the UPID list passed from ATM
 *  Parameters        : [IN]:upids : List of upids to process
                      : [IN]:Total count of UPIDS
 *  Returns           : Status OK if UPIDS are processed successfully otherwise returns NOT_OK
 ******************************************************************************/
ASSET_ACQUISTION_STATUS Saevtb_AssetAcquisition_Request(uint32_t *upids,uint32_t numberUpids)
{
    ASSET_ACQUISTION_STATUS status = ASSET_ACQUISTION_STATUS_OK;
    uint32_t i = 0;
    uint32_t j = 0;
    BOOLEAN skip_this_upid = FALSE;
    BOOLEAN foundAssetData = FALSE;
    SAEVTB_ASSET_ACQUISITION_ASSET_DATA newAssetData;
    uint32_t payload = 0;

    /* 1. If a requested UPID is already present in Catalog and it is valid for rebooking then it is added to Temporary List.
        2. If a requested UPID is already present in Temporary List, then the request is ignored.
        3. If a requested UPID is not present in Temporary List then it is added to Temporary List.
    */

   /* check for valid entry in catalog for rebooking */
   if (AssetAcquisition_RebookValidAssetDataFromCatalog(upids, numberUpids) != ASSET_ACQUISTION_STATUS_OK)
   {
       SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Saevtb_AssetAcquisition_Request", "AssetAcquisition_RebookValidAssetDataFromCatalog(): No Valid Asset Match in Catalog for Requested UPIDs"));
   }

    for(i=0;i<numberUpids;i++)
    {
        SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Saevtb_AssetAcquisition_Request", "UPID Requested For asset acquisition :%d. %d ",i+1,upids[i]));

        skip_this_upid = FALSE;

        for (j=0; j<f_keep_flag_updated_count; j++)
        {
            if (f_upids_with_keep_flag_updated[j] == upids[i])
            {
                SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Saevtb_AssetAcquisition_Request", "Keep Flag updated for the requested UPID : %d ",upids[i]));
                /* skip this upid for adding into the temporary list */
                skip_this_upid = TRUE;
                break;
            }
        }

        if (skip_this_upid == FALSE)
        {
            AssetAcquisition_FindAssetData(upids[i], &foundAssetData);

            if (foundAssetData == TRUE)
            {
                /* Duplicate request. */
                SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Saevtb_AssetAcquisition_Request", "UPID - %d already present in Temporary List", upids[i]));
            }
            else
            {
                /* New UPID request adding to Temporary List */
                /* Setup new asset data for processing. */
                newAssetData.assetState = SAEVTB_ASSET_ACQUISITION_ASSET_STATE_NOT_BOOKED;
                newAssetData.requestState = SAEVTB_ASSET_ACQUISITION_REQUEST_STATE_REQUESTING;

                if (AssetAcquisition_AddAssetData(upids[i], &newAssetData) != ASSET_ACQUISTION_STATUS_OK)
                {
                    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Saevtb_AssetAcquisition_Request", "Failed to add asset data for UPID 0x%X. Max Limit reached", upids[i]));
                    status = ASSET_ACQUISTION_STATUS_MAX_ASSETS;
                    break;
                }
                else
                {
                    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Saevtb_AssetAcquisition_Request", "UPID - %d added to the temporary list", upids[i]));
                    status = ASSET_ACQUISTION_STATUS_OK;
                }
            } 
        }
    }

    /* to print the contents of the temporary list */
    AssetAcquisition_PrintAssetData();

    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Saevtb_AssetAcquisition_Request", "Posting ASP_EV_NEW_UPID_LIST_RECEIVED to ASP task"));

    /* Posting ASP_EV_NEW_UPID_LIST_RECEIVED to ASP task with dummy payload. 
        ASP task will get the UPID list and size by calling Saevtb_AssetAcquisition_GetUpidList() */
    ASP_PostEvent(ASP_EV_NEW_UPID_LIST_RECEIVED, (void *)&payload, sizeof(payload));

    /* Freeing the dynamic memory allocated in AssetAcquisition_RebookValidAssetDataFromCatalog() */
    if(f_upids_with_keep_flag_updated != NULL)
    {
        APIFree((void *)f_upids_with_keep_flag_updated);
        f_upids_with_keep_flag_updated = NULL;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name     : Saevtb_AssetCancel_Request
 *  Description       : Deletes the upid from temporary list
 *  Parameters        : [IN]:upid : upid
 *  Returns           : Status OK if upid is deleted from the temporary list,else return NOT_CANCELLED
 ******************************************************************************/
ASSET_ACQUISTION_STATUS Saevtb_AssetCancel_Request(uint32_t upid)
{
    ASSET_ACQUISTION_STATUS status = ASSET_ACQUISTION_STATUS_CANCELLED;

    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Saevtb_AssetCancel_Request", "UPID Requested For Cancellation :%d",upid));

    status = AssetAcquisition_DeleteAssetData(upid);

    /* to print the contents of the temporary list */
    AssetAcquisition_PrintAssetData();

     if (status == ASSET_ACQUISTION_STATUS_OK)
     {
         status = ASSET_ACQUISTION_STATUS_CANCELLED;
     }
     else
     {
         status = ASSET_ACQUISTION_STATUS_NOT_CANCELLED;
     }
    
    return status;
}

/*******************************************************************************
 *
 *  Function Name     : Saevtb_BookingRequest_AddMatchingPushId
 *  Description       : Group Id for which booking request to be made is added to Crid Store list.
 *  Parameters        : saevtb_data
 *  Returns           : Status 
 ******************************************************************************/
ASSET_ACQUISTION_STATUS Saevtb_BookingRequest_AddMatchingPushId(SKEVTB_DB_DATA *saevtb_data)
{
    ASSET_ACQUISTION_STATUS status = ASSET_ACQUISTION_STATUS_OK;
    CR_PUSH_EVENT_DATA event_data = {0};
    CR_STORE_UPDATE_TYPE  action = 0;

    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Saevtb_BookingRequest_AddMatchingPushId", " Adding Group Id information to Crid Store list."));

     /* Filling the CR event data structure with the infromation from SAEVTB DB */
    event_data.event_id = saevtb_data->event_id;
    event_data.service_id = saevtb_data->service_id;
    event_data.transport_stream_id = saevtb_data->transport_stream_id;
    event_data.original_network_id = saevtb_data->original_network_id;
    event_data.start_time.time = saevtb_data->start_time;
    event_data.start_time.milli = 0;
    event_data.duration = saevtb_data->duration;
    event_data.push_id = saevtb_data->push_id;
    event_data.ucrid = saevtb_data->ucrid;
    event_data.exp_time.time = ConvertExpiryDateToXTime(saevtb_data->push_exp_time);
    event_data.exp_time.milli = 0;

    /*add event to f_push_crid_store*/
    CrAddPushCrid(event_data,&action);

    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Saevtb_BookingRequest_AddMatchingPushId", "Found matching event [%d %d %d %d]",
                                                      event_data.event_id,event_data.service_id,
                                                      event_data.transport_stream_id,event_data.original_network_id));

    return status;
}

/*******************************************************************************
 *
 *  Function Name     : Saevtb_BookingRequest_PostGroupIdtoApp
 *  Description       : Posting the Group Id List to Application for push signup
 *  Parameters        : void
 *  Returns           : void 
 ******************************************************************************/
void Saevtb_BookingRequest_PostGroupIdtoApp(void)
{
    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Saevtb_BookingRequest_PostGroupIdtoApp", "Posting the Group Id List to Application for push signup"));

	/*CRI - Crid Resolver Interface Task function for Posting the Group Id to Application*/
    CriPostGroupIdtoAPP();
}

/*******************************************************************************
 *
 *  Function Name     : Saevtb_BookingRequest_AddMatchingEvent
 *  Description       : UPIDs for which booking request to be made are added to Matching event list.
 *  Parameters        : saevtb_data
 *  Returns           : Status 
 ******************************************************************************/
ASSET_ACQUISTION_STATUS Saevtb_BookingRequest_AddMatchingEvent(SKEVTB_DB_DATA *saevtb_data)
{
    ASSET_ACQUISTION_STATUS status = ASSET_ACQUISTION_STATUS_OK;
    CR_EVENT_DATA event_data = {0};
    CR_STORE_UPDATE_TYPE  action = 0;
    uint64_t file_size_64 = 0U;
    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Saevtb_BookingRequest_AddMatchingEvent", " Adding Event information to Matching event list."));

     /* Filling the CR event data structure with the infromation from SAEVTB DB */
    event_data.event_id = saevtb_data->event_id;
    event_data.service_id = saevtb_data->service_id;
    event_data.transport_stream_id = saevtb_data->transport_stream_id;
    event_data.original_network_id = saevtb_data->original_network_id;
    event_data.series_id = 0;
    event_data.push_id = saevtb_data->push_id;
    event_data.exp_time.time = ConvertExpiryDateToXTime(saevtb_data->push_exp_time);
    event_data.exp_time.milli = 0;
    event_data.ucrid = saevtb_data->ucrid;
    event_data.upid_exp_time.time  = ConvertExpiryDateToXTime(saevtb_data->upid_exp_time);
    event_data.upid_exp_time.milli = 0;
    event_data.start_time.time = saevtb_data->start_time;
    event_data.start_time.milli = 0;
    event_data.duration = saevtb_data->duration;

    event_data.bdl_ce_position_in_te = 0;
    event_data.bdl_content_last_transmission_time= ConvertExpiryDateToXTime(saevtb_data->bdl_content_last_transmission_time);
    file_size_64 = (((uint64_t)(saevtb_data->bdl_content_size_msb)) << 32 ) | (saevtb_data->bdl_content_size_lsb);
    event_data.bdl_content_size_lsword = file_size_64% BYTE_PER_KILO_BYTE;
    event_data.bdl_content_size_msword = file_size_64/ BYTE_PER_KILO_BYTE;
    event_data.bdl_asset_exp_time = ConvertExpiryDateToXTime(saevtb_data->bdl_asset_expiration_date_mjd);
    event_data.is_bdl = TRUE;
    /*Store retrieved events in f_matching_event_store*/
    CrAddMatchingEvent(&event_data, INVALID_SEARCH_TAG, &action);

    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Saevtb_BookingRequest_AddMatchingEvent", "Found matching event [%d %d %d %d]Upid[%u]STime[%u]Duration[%u]UpidExp[%u]LTT[%u]AExp[%u]",
                                                      event_data.event_id,event_data.service_id,
                                                      event_data.transport_stream_id,event_data.original_network_id,event_data.ucrid,event_data.start_time.time,
                                                      event_data.duration,event_data.upid_exp_time.time,event_data.bdl_content_last_transmission_time,event_data.bdl_asset_exp_time));
#ifdef ENABLE_DIAG_BDL_PROBE
    DIAG_LOG_BDL_PROBE_MATCH_EVENT(event_data.ucrid,event_data.event_id,event_data.service_id,event_data.transport_stream_id,event_data.original_network_id,event_data.start_time.time,
                                   event_data.duration,event_data.upid_exp_time.time,event_data.bdl_content_last_transmission_time,event_data.bdl_asset_exp_time,event_data.push_id);
#endif /*ENABLE_DIAG_BDL_PROBE*/

    return status;
}

/*******************************************************************************
 *
 *  Function Name     : Saevtb_BookingRequest_PostMatchingEvents
 *  Description       : Posting the Matching Events List to XTV
 *  Parameters        : void
 *  Returns           : void 
 ******************************************************************************/
void Saevtb_BookingRequest_PostMatchingEvents(void)
{
    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Saevtb_BookingRequest_PostMatchingEvents", " Posting the Matching Events List to XTV"));

    /*CRI - Crid Resolver Interface Task function for Posting the Matching Events List to XTV*/
    CriPostMatchingEventtoXTV();
}
 
/*******************************************************************************
 *
 *  Function Name     : Saevtb_AssetAcquisition_HandleEventDownloaded
 *  Description       : Updates the temporary list by removing the UPID passed which is downloaded successfully. 
 *  Parameters        : UPID
 *  Returns           : Status 
 ******************************************************************************/
ASSET_ACQUISTION_STATUS Saevtb_AssetAcquisition_HandleEventDownloaded(uint32_t upid)
{
    ASSET_ACQUISTION_STATUS status = ASSET_ACQUISTION_STATUS_OK;

    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Saevtb_AssetAcquisition_HandleEventDownloaded", "Updates the temporary list by removing the UPID which is downloaded successfully"));

    status = AssetAcquisition_DeleteAssetData(upid);

    /* to print the contents of the temporary list */
    AssetAcquisition_PrintAssetData();

    return status;
}

/*******************************************************************************
 *
 *  Function Name     : HandleAssetAcquisitionEventBooked
 *  Description       : sets the state as SAEVTB_ASSET_ACQUISITION_ASSET_STATE_BOOKED
 *  Parameters        : Upid
 *  Returns           : void
 ******************************************************************************/
void HandleAssetAcquisitionEventBooked(uint32_t upid)
{
    ASSET_ACQUISTION_STATUS status = ASSET_ACQUISTION_STATUS_OK;

    SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleAssetAcquisitionEventBooked", " UPID -> %d is Booked successfully", upid));

    status = Saevtb_AssetAcquisition_UpdateAssetState(upid, SAEVTB_ASSET_ACQUISITION_ASSET_STATE_BOOKED);

    if (status == ASSET_ACQUISTION_STATUS_NOT_FOUND)
    {
        SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HandleAssetAcquisitionEventBooked", "UPID not found in Temporary List", upid));
    }
}

/*******************************************************************************
 *
 *  Function Name     : HandleAssetAcquisitionEventDownloadFailed
 *  Description       : Posts message to ASP task about download failure
 *  Parameters        : [IN]saevtb_fail_data
 *  Returns           : void
 ******************************************************************************/
void HandleAssetAcquisitionEventDownloadFailed(SAEVTB_ASSET_DOWNLOAD_FAIL_DATA saevtb_fail_data)
/*---------------------------------------------------------------------------*/
{
#ifdef DAI_BDL_DELIVERY
    ASP_PostEvent(ASP_EV_HANDLE_DOWNLOAD_FAILURE, (void *)&saevtb_fail_data,
                                         (sizeof(SAEVTB_ASSET_DOWNLOAD_FAIL_DATA)));
#endif
}

/*******************************************************************************
 *
 *  Function Name     : Saevtb_AssetAcquisition_UpdateAssetState
 *  Description       : Updates the temporary list with the given asset state for given upid
 *  Parameters        : UPID and asset state
 *  Returns           : Status
 ******************************************************************************/

ASSET_ACQUISTION_STATUS Saevtb_AssetAcquisition_UpdateAssetState(uint32_t upid, SAEVTB_ASSET_ACQUISITION_ASSET_STATE asset_state)
{
    uint32_t i=0;
    uint8_t semaphore_error = 0;
    ASSET_ACQUISTION_STATUS status = ASSET_ACQUISTION_STATUS_NOT_FOUND;

    /* Obtain the saevtb booking semaphore */
    OSSemPend(f_saevtb_booking_sem, OS_NO_TIMEOUT, &semaphore_error);

    for (i = 0; i < f_numberAssets; i++)
    {
        if(upid == f_assetDataEntry[i].upid)
        {
            f_assetDataEntry[i].assetData.assetState = asset_state;
            status = ASSET_ACQUISTION_STATUS_OK;
            SKEVT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Saevtb_AssetAcquisition_UpdateAssetState", "Asset state updated to [%d] for upid[%d]",asset_state,upid));
        }
    }

    /* Release the semaphore */
    OSSemPost(f_saevtb_booking_sem);

    return status;

}

/*******************************************************************************
 *
 *  Function Name     : Saevtb_AssetAcquisition_GetAssetState
 *  Description       : returns asset state for given upid
 *  Parameters        : [IN]UPID and [OUT]asset state
 *  Returns           : Status
 ******************************************************************************/

ASSET_ACQUISTION_STATUS Saevtb_AssetAcquisition_GetAssetState(uint32_t upid, SAEVTB_ASSET_ACQUISITION_ASSET_STATE *asset_state)
{
    uint32_t i=0;
    uint8_t semaphore_error = 0;
    ASSET_ACQUISTION_STATUS status = ASSET_ACQUISTION_STATUS_NOT_FOUND;

    /* Obtain the saevtb booking semaphore */
    OSSemPend(f_saevtb_booking_sem, OS_NO_TIMEOUT, &semaphore_error);

    for (i = 0; i < f_numberAssets; i++)
    {
        if(upid == f_assetDataEntry[i].upid)
        {
            *asset_state = f_assetDataEntry[i].assetData.assetState;
            status = ASSET_ACQUISTION_STATUS_OK;
        }
    }

    /* Release the semaphore */
    OSSemPost(f_saevtb_booking_sem);

    return status;

}

/*******************************************************************************
 *
 *  Function Name     : Saevtb_AssetAcquisition_Term
 *  Description       : frees the f_assetDataEntry data stucture
 *  Parameters        :
 *  Returns           :
 ******************************************************************************/
void Saevtb_AssetAcquisition_Term(void)
{
    if(f_assetDataEntry != NULL)
    {
        APIFree((void *)f_assetDataEntry);
        f_assetDataEntry = NULL;
    }
}

