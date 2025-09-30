/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: 
\*****************************************************************************/

#ifndef _ATMLIB_MPL_CONTENT_H_
#define _ATMLIB_MPL_CONTENT_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "stdint.h"
#include "stdbool.h"
#include "system_common.h"
#include "memman_api.h"

/* project include files */
#include "atmlib_api.h"
#include "atmlib_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/** @brief The API status defines */
#define ATMLIB_MPL_CONTENT_STATUS_OK				SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_CONTENT_API, SEVERITY_NONE, 0) 
													/*!< @brief Success status for ATMLIB_MPL_CONTENT_API */
#define ATMLIB_MPL_CONTENT_STATUS_END_OF_LIST		SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_CONTENT_API, SEVERITY_NONE, 1)
													/*!< @brief No more result */
#define ATMLIB_MPL_CONTENT_STATUS_NOT_FOUND		 	SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_CONTENT_API, SEVERITY_NONE, 2)
													/*!< @brief Content not found */
#define ATMLIB_MPL_CONTENT_STATUS_ERROR			 	SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_CONTENT_API, SEVERITY_SEVERE, 3)
													/*!< @brief General error status for ATMLIB_MPL_CONTENT_API */
#define ATMLIB_MPL_CONTENT_STATUS_NOT_SUPPORTED	 	SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_CONTENT_API, SEVERITY_SEVERE, 4)
													/*!< @brief The API is not supported */
#define ATMLIB_MPL_CONTENT_STATUS_NOT_INIT		 	SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_CONTENT_API, SEVERITY_SEVERE, 5)
													/*!< @brief The ATMLIB_MPL_CONTENT is not initialized */
#define ATMLIB_MPL_CONTENT_STATUS_NOT_READY		 	SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_CONTENT_API, SEVERITY_SEVERE, 6)
													/*!< @brief The requested functionality is not ready */
#define ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS 	SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_CONTENT_API, SEVERITY_SEVERE, 7)
													/*!< @brief The supplied parameters are invalid */
#define ATMLIB_MPL_CONTENT_STATUS_OUT_OF_RESOURCES SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_CONTENT_API, SEVERITY_SEVERE, 8)
												/*!< @brief The module is out of resources*/

/** @brief Handle of a asset_request or asset_cancel session */
typedef uint32_t ATMLIB_MPL_CONTENT_SESSION_HANDLE;

#define ATMLIB_MPL_CONTENT_SESSION_HANDLE_INVALID	((uint32_t)0xFFFFFFFFU)  /* TBD casting to ATMLIB_MPL_CONTENT_SESSION_HANDLE or 
																				change ATMLIB_MPL_CONTENT_SESSION_HANDLE to define*/
/** @brief Contains information for a specific ad instance */
typedef struct AD_CONTENT_INFO_ 
{
	uint32_t	nAdInstanceID; 					   /*!< @brief Ad instance identifier (UPID) */
	uint32_t	nDuration; 						   /*!< @brief Duration in milliseconds of the instance*/
	xint64_t	nInPts; 				           /*!< @brief In pts */
	xint64_t 	nOutPts; 						   /*!< @brief Out pts */
	SYSTEMLOCATOR_Handle hSystemLocator;		   /*!< @brief System_locator handle */
}AD_CONTENT_INFO;

/** @brief Status of asset */
typedef enum ATMLIB_CONTENT_ASSET_STATUS_
{
	E_CONTENT_ASSET_STATUS_UNAVAILABLE = 0U, /*DEFAULT value: Asset has been requested or booked, but is not fully recorded*/
	E_CONTENT_ASSET_STATUS_AVAILABLE	     /*Asset is fully recorded (and is therefore available for inserting in playlists)*/
}ATMLIB_CONTENT_ASSET_STATUS;

/** @brief Status of asset acquisition when receiving a notification */
typedef enum ATMLIB_CONTENT_ASSET_ACQUISITION_STATE_
{
	E_CONTENT_ASSET_ACQUISITION_STATE_AVAILABLE = 0U, /*Asset is available*/
	E_CONTENT_ASSET_ACQUISITION_STATE_TO_BE_DEL,	    /*Asset should be deleted*/
	E_CONTENT_ASSET_ACQUISITION_STATE_TO_BE_DEL_AND_REBOOK	    /*Asset should be deleted and rebooked*/
}ATMLIB_CONTENT_ASSET_ACQUISITION_STATE;
	
/** @brief states of BDL assets*/
typedef enum ATMLIB_CONTENT_ASSET_STATE_
{
    E_ATMLIB_CONTENT_ASSET_STATE_UNKNOWN=0U,
    E_ATMLIB_CONTENT_ASSET_STATE_REQUESTED,
    E_ATMLIB_CONTENT_ASSET_STATE_BOOKED,
    E_ATMLIB_CONTENT_ASSET_STATE_DOWNLOADED,
    E_ATMLIB_CONTENT_ASSET_STATE_FAILED,
    E_ATMLIB_CONTENT_ASSET_STATE_SUSPENDED,
    E_ATMLIB_CONTENT_ASSET_STATE_CANCELLED,
    E_ATMLIB_CONTENT_ASSET_STATE_DELETED,
    E_ATMLIB_CONTENT_ASSET_STATE_LAST_VALUE
}ATMLIB_CONTENT_ASSET_STATE;

/** @brief Info of asset */
typedef struct ATMLIB_CONTENT_ASSET_INFO_
{	
	uint32_t instance_id;					 		/*!< @brief Ad instance identifier (UPID) */	
	ATMLIB_CONTENT_ASSET_STATUS asset_status;		/*!< @brief ad instance status */
}ATMLIB_CONTENT_ASSET_INFO;

/** @brief Type of asset request  */
typedef uint32_t ATMLIB_ASSET_ACQUISITION_TYPE;

#define ASSET_ACQUISITION_TYPE_REQUEST	0U		/* Requested */
#define ASSET_ACQUISITION_TYPE_CANCEL	1U		/* Cancelled */
#define NUM_ASSET_ACQUISITION_TYPES		2U

/**
 * @brief Callback function to be called when MPL is in Ready state
 */
typedef void (*ATM_MPL_CONTENT_NOTIFY_READY)(void);

/**
 * @brief Callback function to be called when MPL is in Asset_Acquisition_Enabled state
 */
typedef void (*ATMLIB_MPL_CONTENT_NOTIFY_ASSET_ACQUISITION_ENABLED)(void);  /*TBD - ATM_MPL_CONTENT_ASSET_ACQUISITION_ENABLED_CB*/

/**
 * @brief Callback function to notify that an asset is available or should be deleted
 * @param[in] instance_id 			instance id (also known as UPID)
 * @param[in] asset_state 			the state of the asset - available or should be deleted
 */
typedef void (*ATMLIB_MPL_CONTENT_NOTIFY_ASSET_STATE)(uint32_t								 instance_id, 					
													  ATMLIB_CONTENT_ASSET_ACQUISITION_STATE asset_state);

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
/** @brief   Initializes this module.  (to be called in SYSINIT PREPARE state)
    @return ATMLIB_MPL_CONTENT_STATUS_OK if ok, ATMLIB_MPL_CONTENT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_Init(MEMMAN_API_MemoryPoolHandle *pMemPool);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Terminates this module.  
    @return ATMLIB_MPL_CONTENT_STATUS_OK if ok, ATMLIB_MPL_CONTENT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Function to be called when entering SYSINIT PVR state
	@param [in] notify_func		Callback to be called when The component is reay to work
    @return ATMLIB_MPL_CONTENT_STATUS_OK if ok, ATMLIB_MPL_CONTENT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_PvrState(ATM_MPL_CONTENT_NOTIFY_READY notify_func);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Register function to get a notification that MPL is in Asset_Acquisition_Enabled state
	@param [in] notify_func_enabled			callback to be called when when MPL is in Asset_Acquisition_Enabled state
	@param [in] notify_func_asset_state		callback to be called when when an event is available or deleted
    @return ATMLIB_MPL_CONTENT_STATUS_OK if ok, ATMLIB_MPL_CONTENT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_EnableAssetAcquisition(ATMLIB_MPL_CONTENT_NOTIFY_ASSET_ACQUISITION_ENABLED notify_func_enabled,
														ATMLIB_MPL_CONTENT_NOTIFY_ASSET_STATE				notify_func_asset_state);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Change the MPL state to Asset_Acquisition_Disable
    @return ATMLIB_MPL_CONTENT_STATUS_OK if ok, ATMLIB_MPL_CONTENT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_DisableAssetAcquisition(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Starts an asset_request or asset_cancel session. 
		Note that one session only can be opened for asset_cancel or asset_request each.  (e.g. cannot open 2 request sessions simultaneously)
		Order of calling is: (1) ATMLIB_MPL_CONTENT_StartSession
					(2) for each instance_id: ATMLIB_MPL_CONTENT_AssetRequest(instance_id) or ATMLIB_MPL_CONTENT_CancelAssetRequest(instance_id)
					(3) ATMLIB_MPL_CONTENT_EndSession	
	@param [out] session_handle		handle to asset request/cancel session

    @return ATMLIB_MPL_CONTENT_STATUS_OK if ok, ATMLIB_MPL_CONTENT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_StartSession(ATMLIB_MPL_CONTENT_SESSION_HANDLE * session_handle, ATMLIB_ASSET_ACQUISITION_TYPE acquisition_type);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Ends an asset_request or asset_cancel session. 
		Order of calling is: (1) ATMLIB_MPL_CONTENT_StartSession
					(2) for each instance_id: ATMLIB_MPL_CONTENT_AssetRequest(instance_id) or ATMLIB_MPL_CONTENT_CancelAssetRequest(instance_id)
					(3) ATMLIB_MPL_CONTENT_EndSession		

	@param [in] session_handle		handle to asset request/cancel session

    @return ATMLIB_MPL_CONTENT_STATUS_OK if ok, ATMLIB_MPL_CONTENT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_EndSession(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Cancel an asset_request or asset_cancel session. This will cancel all instances that were requested to be booked or cancelled
		Order of calling is: (1) ATMLIB_MPL_CONTENT_StartSession
					(2) for each instance_id: ATMLIB_MPL_CONTENT_AssetRequest(instance_id) or ATMLIB_MPL_CONTENT_CancelAssetRequest(instance_id)
					(3) ATMLIB_MPL_CONTENT_CancelSession		

	@param [in] session_handle		handle to asset request/cancel session

    @return ATMLIB_MPL_CONTENT_STATUS_OK if ok, ATMLIB_MPL_CONTENT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_CancelSession(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Request an asset. Several assets can be requested in a single session by calling this function for each instance_id
		Order of calling is: (1) ATMLIB_MPL_CONTENT_StartSession
					(2) for each instance_id: ATMLIB_MPL_CONTENT_AssetRequest(instance_id) 
					(3) ATMLIB_MPL_CONTENT_EndSession	
					
	@param [in] session_handle		handle to asset request/cancel session
	@param [in] instance_id			instance id (also known as UPID)
	
    @return ATMLIB_MPL_CONTENT_STATUS_OK if ok, ATMLIB_MPL_CONTENT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_AssetRequest(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle, 
											  uint32_t instance_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Cancel an asset. Several assets can be cancelled in a single session by calling this function for each instance_id
		Order of calling is: (1) ATMLIB_MPL_CONTENT_StartSession
					(2) for each instance_id: ATMLIB_MPL_CONTENT_CancelAssetRequest(instance_id)
					(3) ATMLIB_MPL_CONTENT_EndSession	
	@param [in] session_handle		handle to asset request/cancel session
	@param [in] instance_id			instance id (also known as UPID)
	
    @return ATMLIB_MPL_CONTENT_STATUS_OK if ok, ATMLIB_MPL_CONTENT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_CancelAssetRequest(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle, 
													uint32_t instance_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   
	@return ATMLIB_MPL_CONTENT_STATUS_OK if ok, 
	        ATMLIB_MPL_CONTENT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_SyncStart(void); 
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Gets stored content from general db (PCAT, in Fusion), instance id & booking status of the instance (available or unavailable)
		This function can be called once only, during boot. (If there is a need to call more than once, need to change prototype and probably add a handle)
		On the first time, it creates the pcat client_id & the view.  (due to PCAT restriction that view & client need to be created in the context of the thread calling this API)
		Note: only to be called from CAMPMAN's context

	@param [out] asset_info			asset_information
			
    @return ATMLIB_MPL_CONTENT_STATUS_OK if ok, 
	        ATMLIB_MPL_CONTENT_STATUS_END_OF_LIST if there are no more instances
	        ATMLIB_MPL_CONTENT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_SyncGetStoredContent(ATMLIB_CONTENT_ASSET_INFO *asset_info); 
/*===========================================================================*/

/*===========================================================================*/
/** @brief Deletes asset from CONTENT DB
	       On the first time, it creates the pcat client_id & the view.  (due to PCAT restriction that view & client need to be created in the context of the thread calling this API)
	       Note: only to be called from ATMLIB's context

	@param [in] instance_id			instance id (also known as UPID)
		
    @return ATMLIB_MPL_CONTENT_STATUS_OK if ok, 
	        ATMLIB_MPL_CONTENT_STATUS_NOT_FOUND if instance is not in PCAT DB
	        ATMLIB_MPL_CONTENT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_DeleteAsset(uint32_t	instance_id);
/*===========================================================================*/  

/*===========================================================================*/
/** @brief  Gets information from general DB (PCAT, in Fusion) for an instance_id. 
	        On the first time, it creates the pcat client_id & the view.  (due to PCAT restriction that view & client need to be created in the context of the thread calling this API)
	        Note: only to be called from ATMLIB's context

	@param [in] instance_id			instance id (also known as UPID)
	@param [out] pAdInfo			struct of info
		
	@return ATMLIB_MPL_CONTENT_STATUS_OK if ok, 
	        ATMLIB_MPL_CONTENT_STATUS_NOT_FOUND if instance is not in PCAT DB
	        ATMLIB_MPL_CONTENT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_GetAdInfoByInstanceID(uint32_t	instance_id, 
													   AD_CONTENT_INFO	*pAdInfo);
/*===========================================================================*/  
/*===========================================================================*/
/** @brief   Checks if cancel\request array are full
	@param [in] session_handle		handle to asset request/cancel session
	@param [out] pIsFulll			indicates array is full or not
	@param [out] pOutMaxAssetsAllowed	indicates maximum number of assets allowed 

    @return ATMLIB_MPL_CONTENT_STATUS_OK if ok, ATMLIB_MPL_CONTENT_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_IsSessionFull(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle, 
											        uint32_t *pOutMaxAssetsAllowed, bool *pIsFull);

/*===========================================================================*/
/** @brief   outputs maximum number of assets allowed
	@param [out] pOutMaxAssetsAllowed	indicates maximum number of assets allowed 

    @return ATMLIB_MPL_CONTENT_STATUS_OK if ok, ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS for invalid output pointer
*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_GetMaxAssetsAllowed(uint32_t *pOutMaxAssetsAllowed);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Get the current state of BDL Asset.
    @param [in]  upid           BDL Asset UPID Value.
    @param [out] asset_state    current state of the Asset.

    @return ATMLIB_MPL_CONTENT_STATUS_OK if Success.
            ATMLIB_MPL_CONTENT_STATUS_ERROR in case of failure.

    Function to get the current state of BDL Asset. it handles the below functional steps...
    1.Get the catalog handle from the atm_mpl_content_pcat and use this handle and UPID values to
      get the program handle of the BDL asset.
      If UPID is not found in the catalog, it's not an ERROR. which means that the asset might have not yet Added
      into catalog (Either Asset is not requested or not booked).
    2.Cross-Check the UPID and Program Handle.
    3.Check the Asset is Cancelled or Deleted from Catalog.
        is_keep=FALSE --> Asset Deleted/Cancelled
        is_keep=TRUE  --> Asset is NOT Deleted/Cancelled
    4.Verify the Asset is BDL.
        is_strategy_bdl=TRUE  --> BDL Asset
        is_strategy_bdl=FALSE --> NOT a BDL Asset
    5.Get the Current Asset State.
        It handles the below Asset state of a given BDL asset.
        E_ATMLIB_CONTENT_ASSET_STATE_UNKNOWN    - If UPID is not found in the catalog.
        E_ATMLIB_CONTENT_ASSET_STATE_DELETED    - If Asset is Deleted from the catalog.
        E_ATMLIB_CONTENT_ASSET_STATE_BOOKED     - If Asset is booked for downloading.
        E_ATMLIB_CONTENT_ASSET_STATE_DOWNLOADED - If Asset is downloaded.
        E_ATMLIB_CONTENT_ASSET_STATE_FAILED     - If Asset Download is failed.
        E_ATMLIB_CONTENT_ASSET_STATE_SUSPENDED  - If Asset downloading is suspended.
*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_GetAssetState(unsigned long upid, ATMLIB_CONTENT_ASSET_STATE *asset_state);
/*===========================================================================*/

/*===========================================================================*/

#endif /*_ATMLIB_MPL_CONTENT_H_*/

