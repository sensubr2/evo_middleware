/*****************************************************************************
*  Copyright (c) 2020  : Synamedia
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  core
*  Task/Module Name    :  saevtb Booking
*  File Name           :  saevtb_booking.h
*  Author              :  Suresh Kumar
*  Originated          :  23/03/20
*
*  Description         :  Header file containing prototypes for entry points in
*                      :  saevtb booking
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   sthinaka  $$Date:   Mar 23 2020 13:27:50  $
*
******************************************************************************/

#ifndef SAEVTB_BOOKING_HEADER
#define SAEVTB_BOOKING_HEADER

#ifndef MAX_BDL_ASSET_ACQUISITION_LIST_SIZE
#define MAX_BDL_ASSET_ACQUISITION_LIST_SIZE    (1000)
#endif

#define ASSET_ACQUISTION_STATUS_OK     (0)
#define ASSET_ACQUISTION_STATUS_NOT_OK (1)
#define ASSET_ACQUISTION_STATUS_NOT_FOUND (2)
#define ASSET_ACQUISTION_STATUS_CANCELLED (3)
#define ASSET_ACQUISTION_STATUS_NOT_CANCELLED (4)
#define ASSET_ACQUISTION_STATUS_MAX_ASSETS (5)

typedef uint32_t ASSET_ACQUISTION_STATUS;

/*****************
** Enumerations **
*****************/

/** @brief Asset state */
typedef enum
{
    SAEVTB_ASSET_ACQUISITION_ASSET_STATE_UNDEF = 0U,
    SAEVTB_ASSET_ACQUISITION_ASSET_STATE_NOT_BOOKED,    /**< @brief Asset has not been booked for download */
    SAEVTB_ASSET_ACQUISITION_ASSET_STATE_BOOKED,            /**< @brief Asset is booked for download */
    SAEVTB_ASSET_ACQUISITION_ASSET_STATE_INCOMPLETE,     /**< @brief Asset has been incompletely recorded */
    SAEVTB_ASSET_ACQUISITION_ASSET_STATE_RECORDED,        /**< @brief Asset has been completely recorded */
    SAEVTB_ASSET_ACQUISITION_ASSET_STATE_RECORDING_FAILED,
    SAEVTB_ASSET_ACQUISITION_ASSET_STATE_WAITING_DELETE,
    SAEVTB_ASSET_ACQUISITION_ASSET_STATE_LAST_VALUE
} SAEVTB_ASSET_ACQUISITION_ASSET_STATE;

/** @brief Asset state */
typedef enum
{
    SAEVTB_ASSET_ACQUISITION_REQUEST_STATE_UNDEF = 0U,
    SAEVTB_ASSET_ACQUISITION_REQUEST_STATE_REQUESTING,                   /**< @brief Processing asset request */
    SAEVTB_ASSET_ACQUISITION_REQUEST_STATE_REQUESTED,                     /**< @brief Asset requested */
    SAEVTB_ASSET_ACQUISITION_REQUEST_STATE_CANCELLING,                    /**< @brief Processing asset cancel */
    SAEVTB_ASSET_ACQUISITION_REQUEST_STATE_CANCELLING_UNKNOWN,  /**< @brief Processing cancel of asset that was not requested */
    SAEVTB_ASSET_ACQUISITION_REQUEST_STATE_LAST_VALUE
} SAEVTB_ASSET_ACQUISITION_REQUEST_STATE;

typedef enum
{
    SAEVTB_ASSET_STAT_SUSPENDED = 0U,
    SAEVTB_ASSET_STAT_FAILED,
    SAEVTB_ASSET_STAT_REMOVED
}SAEVTB_ASSET_DOWNLOAD_FAIL_STATUS;

/** @brief Asset data */
typedef struct
{
    SAEVTB_ASSET_ACQUISITION_ASSET_STATE assetState;
    SAEVTB_ASSET_ACQUISITION_REQUEST_STATE requestState;
} SAEVTB_ASSET_ACQUISITION_ASSET_DATA;

/** @brief Asset data entry selected by the upid */
typedef struct
{
    uint32_t upid;
    SAEVTB_ASSET_ACQUISITION_ASSET_DATA assetData;
} SAEVTB_ASSET_ACQUISITION_ASSET_DATA_ENTRY;

/** @brief Asset data entry selected by the upid */
typedef struct
{
    XCATHANDLE cat_handle;
    XULONG upid;
    SAEVTB_ASSET_DOWNLOAD_FAIL_STATUS event_status;
} SAEVTB_ASSET_DOWNLOAD_FAIL_DATA;

/******************************************************************************
* EXTERNALLY VISIBLE FUNCTIONS
******************************************************************************/

/*******************************************************************************
 *
 *  Function Name     : Saevtb_AssetAcquisition_Init
 *  Description          : Initialize the Asset Acquisition
 *  Parameters          : void
                               : 
 *  Returns               : Status ASSET_ACQUISTION_STATUS_OK /ASSET_ACQUISTION_STATUS_NOT_OK
 ******************************************************************************/
ASSET_ACQUISTION_STATUS Saevtb_AssetAcquisition_Init(void);

/********************************************************************************
 *   Function Name     : Saevtb_AssetAcquisition_Request
 *   Description       : Stores the UPID list passed from ATM
 *   Parameters        : [IN]:upids : List of upids to process
 *                     : [IN]:Total count of UPIDS
 *   Returns           : Status OK if UPIDS are processed successfully otherwise returns NOT_OK
 *******************************************************************************/
ASSET_ACQUISTION_STATUS Saevtb_AssetAcquisition_Request(uint32_t *upids,uint32_t numberUpids);

 /*******************************************************************************
 *
 *  Function Name     : Saevtb_AssetAcquisition_GetTempListSize
 *  Description       : returns the size of temporary list
 *  Parameters        :
 *  Returns           : TempList_size
 ******************************************************************************/
uint32_t Saevtb_AssetAcquisition_GetTempListSize(void);

 /*******************************************************************************
 *
 *  Function Name     : Saevtb_AssetAcquisition_GetUpidList
 *  Description       : gets only the upid list from temporary list
 *  Parameters        :
 *  Returns           :  list_size
 ******************************************************************************/
uint32_t Saevtb_AssetAcquisition_GetUpidList(uint32_t *upid_list);

/*******************************************************************************
 *
 *  Function Name     : Saevtb_AssetCancel_Request
 *  Description       : Deletes the upid from temporary list
 *  Parameters        : [IN]:upid : upid
 *  Returns           : Status OK if upid is deleted from the temporary list
 ******************************************************************************/
ASSET_ACQUISTION_STATUS Saevtb_AssetCancel_Request(uint32_t upid);

/*******************************************************************************
 *
 *  Function Name     : Saevtb_BookingRequest_AddMatchingPushId
 *  Description       : Group Id for which booking request to be made is added to Crid Store list.
 *  Parameters        : saevtb_data
 *  Returns           : Status 
 ******************************************************************************/
ASSET_ACQUISTION_STATUS Saevtb_BookingRequest_AddMatchingPushId(SKEVTB_DB_DATA *saevtb_data);

/*******************************************************************************
 *
 *  Function Name     : Saevtb_BookingRequest_PostGroupIdtoApp
 *  Description       : Posting the Group Id List to Application for signup
 *  Parameters        : void
 *  Returns           : void 
 ******************************************************************************/
void Saevtb_BookingRequest_PostGroupIdtoApp(void);

/*******************************************************************************
 *
 *  Function Name     : Saevtb_BookingRequest_AddMatchingEvent
 *  Description       : UPIDs for which booking request to be made are added to Matching event list.
 *  Parameters        : saevtb_data
 *  Returns           : Status 
 ******************************************************************************/
ASSET_ACQUISTION_STATUS Saevtb_BookingRequest_AddMatchingEvent(SKEVTB_DB_DATA *saevtb_data);

/*******************************************************************************
 *
 *  Function Name     : Saevtb_BookingRequest_PostMatchingEvents
 *  Description       : Posting the Matching Events to XTV
 *  Parameters        : void
 *  Returns           : void 
 ******************************************************************************/
void Saevtb_BookingRequest_PostMatchingEvents(void);

/*******************************************************************************
 *
 *  Function Name     : Saevtb_AssetAcquisition_HandleEventDownloaded
 *  Description       : Updates the temporary list by removing the UPID passed which is downloaded successfully. 
 *  Parameters        : UPID
 *  Returns           : Status 
 ******************************************************************************/
ASSET_ACQUISTION_STATUS Saevtb_AssetAcquisition_HandleEventDownloaded(uint32_t upid);

/*******************************************************************************
 *
 *  Function Name     : Saevtb_AssetAcquisition_UpdateAssetState
 *  Description       : Updates the temporary list with the given asset state for given upid
 *  Parameters        : UPID and asset state
 *  Returns           : Status
 ******************************************************************************/
ASSET_ACQUISTION_STATUS Saevtb_AssetAcquisition_UpdateAssetState(uint32_t upid, SAEVTB_ASSET_ACQUISITION_ASSET_STATE asset_state);

/*******************************************************************************
 *
 *  Function Name     : Saevtb_AssetAcquisition_GetAssetState
 *  Description       : returns asset state for given upid
 *  Parameters        : [IN]UPID and [OUT]asset state
 *  Returns           : Status
 ******************************************************************************/
ASSET_ACQUISTION_STATUS Saevtb_AssetAcquisition_GetAssetState(uint32_t upid, SAEVTB_ASSET_ACQUISITION_ASSET_STATE *asset_state);

/*******************************************************************************
 *
 *  Function Name     : HandleAssetAcquisitionEventDownloadFailed
 *  Description       : Posts message to ASP task about download failure
 *  Parameters        : [IN]saevtb_fail_data
 *  Returns           : void
 ******************************************************************************/
void HandleAssetAcquisitionEventDownloadFailed(SAEVTB_ASSET_DOWNLOAD_FAIL_DATA saevtb_fail_data);

/*******************************************************************************
 *
 *  Function Name     : HandleAssetAcquisitionEventBooked
 *  Description       : sets the state as SAEVTB_ASSET_ACQUISITION_ASSET_STATE_BOOKED
 *  Parameters        : Upid
 *  Returns           : void
 ******************************************************************************/
void HandleAssetAcquisitionEventBooked(uint32_t upid);

/*******************************************************************************
 *
 *  Function Name     : Saevtb_AssetAcquisition_Term
 *  Description       : frees the f_assetDataEntry stuctures
 *  Parameters        :
 *  Returns           :
 ******************************************************************************/
void Saevtb_AssetAcquisition_Term(void);

#endif /* SAEVTB_BOOKING_HEADER */


