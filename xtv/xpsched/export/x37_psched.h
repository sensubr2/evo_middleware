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
 \Purpose: PSCHED part of XTT037 interface for XTV Services
\*****************************************************************************/

#ifndef _X37_PSCHED_H_
#define _X37_PSCHED_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"  /* general type information */
#include "x37_common.h"  /* Common 37 API definitions */
#include "xtvser_comp_ids.h"   /* component ids to be used in error codes generation */
#include "x37_xdevman.h"
#include "x37_ctlg.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************/
/** @addtogroup xtv_error_codes */
/* @{ */
/* values up to 20 are reserved for general errors in xtvtypes.h */
#define XSTATUS_WAIT_STOP_CONVERSION  ((XSTATUS)38) /*!< @brief The function failed because it cannot delete until PECM conversion stops*/
#define XSTATUS_DOWN_SIZE			  ((XSTATUS)47) /*!< @brief The function failed because it underflowed a minimum limit. */
/* @} */

/*****************************************************************************/
/** @addtogroup x37_module_error_values */
/* @{ */
/* Module-specific error codes section */

/* XQUOTA error codes */
#define XQUOTA_ERR_INVALID_PARAMS	X_ERR_CREATE(_XQUOTA_MODULE,XSTATUS_INVALID_PARAMS,"")  /*!< @brief The quota function failed because
																										of invalid parameters */
#define XQUOTA_ERR_OVER_SIZE		X_ERR_CREATE(_XQUOTA_MODULE,XSTATUS_OVER_SIZE,"")  /*!< @brief A quota that contains more content
																							than its maximum size was accessed. */
#define XQUOTA_ERR_DOWN_SIZE		X_ERR_CREATE(_XQUOTA_MODULE,XSTATUS_DOWN_SIZE,"")  /*!< @brief An attempt to modify quota size failed
																				because quota contained more content than its new size. */
#define XQUOTA_ERR_OUT_OF_RANGE		X_ERR_CREATE(_XQUOTA_MODULE,XSTATUS_OUT_OF_RANGE,"") /*!< @brief Quota function was called */

#define XQUOTA_ERR_DISK_NOT_ACTIVE		X_ERR_CREATE(_XQUOTA_MODULE,XSTATUS_DISK_NOT_ACTIVE,"") /*!< @brief Quota part from non-active disk */
																								
#define XQUOTA_ERR_OBSOLETE_PART		X_ERR_CREATE(_XQUOTA_MODULE,XSTATUS_NO_MATCH,"") /*!< @brief Quota part no longer exists */

/* @} */
/*****************************************************************************/
/* XTV Services notifications section */
/** @addtogroup x37_notify_types */
/* @{ */
#define     E_XQUOTA_NOTIFY_QUOTA_PART_ENABLED (E_XQUOTA_NOTIFY_RANGE_START/*410*/) /*!< @brief A new quota part was activated.
									    @id The quota part handle activated
									    @payload No additional information
									   	@group #F_XCLIENT_MSG_GROUP_XQUOTA_EVENTS */
#define     E_XQUOTA_NOTIFY_QUOTA_PART_DISABLED (E_XQUOTA_NOTIFY_RANGE_START+1) /*!< @brief A quota part was removed.
									    @id The quota part handle removed
									    @payload No additional information
									   	@group #F_XCLIENT_MSG_GROUP_XQUOTA_EVENTS */
#define		E_XQUOTA_NOTIFY_LAST (E_XQUOTA_NOTIFY_RANGE_END/*414*/)
/* @} */

/*****************************************************************************/
/* XQUOTA definitions section */

/** @addtogroup x37_psched  */
/* @{ */

/* Version string */
#define X37_PSCHED_VERSION "X37_PSCHED (A) 1.0.0"  /*!< @brief API version string. Can be used by clients in their "what.com" strings so that integrators can
								verify compatibility.*/
/* @} */

/** @addtogroup x37_quota  */
/* @{ */

#define XQUOTA_ID_ILLEGAL		(0xFFFFFFFF) /*!< @brief Illegal quota ID value. */

#define XQUOTA_ID_DEFAULT		(0) /*!< @brief The default quota ID. */
#define XQUOTA_ID_USER			(1) /*!< @brief The user quota ID. */
#define XQUOTA_ID_NETWORK		(2) /*!< @brief The  network quota ID */
#define XQUOTA_ID_UNASSIGNED	(3) /*!< @brief The network quota ID */

#define XQUOTA_MAX_QUOTAS		(4) /*!< @brief The maximum number of supported disk quota types. */

#define XQUOTA_MAX_DEVICES		XDEVMAN_MAX_DEVICES /*!< @brief The maximum number of simultaneously active devices. */

/** @brief part handle, reference to quota object defined by device and quota type */
typedef XQUOTA_ID XQUOTA_PART_HANDLE;

#define XQUOTA_PART_ILLEGAL		(0xFFFFFFFF) /*!< @brief Illegal part handle value. */

/* @} */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************/
/* XQUOTA functions section */

/** @addtogroup x37_quota  */
/* @{ */

/*===========================================================================*/
/** @brief     Retrieves the maximum size of the quota (in KB).
    @param[in] id 		The identifier for the quota part.
    @param[out] pSize 		The maximum size of the quota (in KB).
    @return #XSTATUS_OK             Upon successful completion.
	@return #XQUOTA_ERR_INVALID_PARAMS if quota is not present.
    @return Other #XSTATUS value if an error occurred.
    @see  XQUOTA_GetMaxSizeInSeconds()
*/
PUBFUNC XSTATUS XQUOTA_GetMaxSizeInKB(_in_ XQUOTA_PART_HANDLE id,
				      _out_ XULONG* pSize                                      /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief     Retrieves the size of the free space in the quota (in KB).
    @param[in] id 		The identifier for the quota part.
    @param[out] pSize 		The Free size of the quota (in KB).
    @return #XSTATUS_OK             Upon successful completion.
	@return #XQUOTA_ERR_OBSOLETE_PART Quota part is no longer available.
	@return #XQUOTA_ERR_OUT_OF_RANGE Quota part is illegal
    @return #XQUOTA_ERR_OVER_SIZE    Quota part contains more content than its size.
    @return Other #XSTATUS value An error occurred.
    @see  XQUOTA_GetFreeSizeInSeconds()
*/
PUBFUNC XSTATUS XQUOTA_GetFreeSizeInKB(_in_ XQUOTA_PART_HANDLE id,
				       _out_ XULONG* pSize                                    /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief     Retrieves the size of the used space in the quota (in KB).
    @param[in] id 		The identifier for the quota part.
    @param[out] pSize 		The used size of the quota (in KB).
    @return #XSTATUS_OK             Upon successful completion.
	@return #XQUOTA_ERR_INVALID_PARAMS if quota is not present.
    @return Other #XSTATUS value if an error occurred.
 	@see  XQUOTA_GetUsedSizeInSeconds()
*/
PUBFUNC XSTATUS XQUOTA_GetUsedSizeInKB(_in_ XQUOTA_PART_HANDLE id,
				       _out_ XULONG* pSize                                    /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief     Retrieves the maximum size of a space in the quota in seconds.
    @param[in] id 		The identifier for the quota part.
    @param[out] pDuration  The maximum duration of the quota (estimation in seconds).
    @return #XSTATUS_OK             Upon successful completion.
	@return #XQUOTA_ERR_INVALID_PARAMS if quota is not present.
    @return Other #XSTATUS value if an error occurred.
 	@see  XQUOTA_GetMaxSizeInKB()
*/
PUBFUNC XSTATUS XQUOTA_GetMaxSizeInSeconds(_in_ XQUOTA_PART_HANDLE id,
					   _out_ XDURATION* pDuration                        /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief     Retrieves size of the free space in the quota in seconds.
    @param[in] id 		The identifier for the quota part.
    @param[out] pDuration  The duration of the quota that is free (estimation in seconds).
    @return #XSTATUS_OK             Upon successful completion.
	@return #XQUOTA_ERR_INVALID_PARAMS if quota is not present.
    @return #XQUOTA_ERR_OVER_SIZE    if quota contains more content than its size.
    @return Other #XSTATUS value if an error occurred.
 	@see  XQUOTA_GetFreeSizeInKB()
*/
PUBFUNC XSTATUS XQUOTA_GetFreeSizeInSeconds(_in_ XQUOTA_PART_HANDLE id,
		       		  	    _out_ XDURATION* pDuration                       /* \XRPC OUT */  );
/*==========================================================================*/

/*===========================================================================*/
/** @brief     Retrieves size of the free space in the quota in seconds.
    @param[in] id 		The identifier for the quota part.
    @param[out] pDuration  The duration of the quota used (estimation in seconds)
    @return #XSTATUS_OK             Upon successful completion.
	@return #XQUOTA_ERR_INVALID_PARAMS if quota is not present.
    @return Other #XSTATUS value if an error occurred.
 	@see  XQUOTA_GetUsedSizeInKB()
*/
PUBFUNC XSTATUS XQUOTA_GetUsedSizeInSeconds(_in_ XQUOTA_PART_HANDLE id,
				  	    _out_ XDURATION* pDuration          /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief	This function sets pIs_present to XTRUE if quota quota_id is defined.
    @param[in] id     Quota part`s identifier
    @param[out] pIs_present  	XTRUE if the quota is present, otherwise XFALSE
    @return #XSTATUS_OK             Upon successful completion.
	@return #XQUOTA_ERR_OUT_OF_RANGE if part handle is illegal
    @return Other #XSTATUS value if an error occurred.

	This function will be accessible even if the disk is currently in sleep mode.
*/
PUBFUNC XSTATUS XQUOTA_IsPresent (_in_ XQUOTA_PART_HANDLE part,
                                  _out_ XBOOL* pIs_present  /* \XRPC OUT */ );
/*==========================================================================*/

/*==========================================================================*/
/** @brief	This function is used to get the part of type id on the device 
	referenced by devID.
    @param[in] devHandle     Handle of the device
    @param[in] id     Quota type identifier
    @param[out] part Reference to quota part if present
    @return #XSTATUS_OK             Upon successful completion.
	@return #XSTATUS_ERROR if the part doesn't exist
*/
PUBFUNC XSTATUS XQUOTA_GetPartHandle(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle,
									_in_ XQUOTA_ID id,
									_out_ XQUOTA_PART_HANDLE *part  /* \XRPC OUT */ );
/*==========================================================================*/

/*==========================================================================*/
/** @brief	This function is used to get the quota type of the named part 
    @param[in] part Handle of the quota part
    @param[out] id     Reference to the quota type
    @return #XSTATUS_OK    Upon successful completion.
	@return #XSTATUS_ERROR if the part doesn't exist
*/
PUBFUNC XSTATUS XQUOTA_GetPartQuotaID(_in_ XQUOTA_PART_HANDLE part,
										_out_ XQUOTA_ID *id  /* \XRPC OUT */ );
/*==========================================================================*/

/*==========================================================================*/
/** @brief	This function is used to get the device handle of the named part 
    @param[in] part Handle of the quota part
    @param[out] devHandle Reference to the device handle
    @return #XSTATUS_OK    Upon successful completion.
	@return #XSTATUS_ERROR if the part doesn't exist
*/
PUBFUNC XSTATUS XQUOTA_GetPartDeviceHandle(_in_ XQUOTA_PART_HANDLE part,
										_out_ XDEVMAN_LOGICAL_DEVICE_HANDLE *devHandle  /* \XRPC OUT */ );

/*==========================================================================*/

/*==========================================================================*/
/** @brief	This function returns the number of parts of quota type id
    @param[in] id     Quota type identifier
    @param[out] numParts Reference to the number of parts
    @return #XSTATUS_OK    Upon successful completion.
	@return #XSTATUS_ERROR If id is out of range
*/
PUBFUNC XSTATUS XQUOTA_GetNumOfParts(_in_ XQUOTA_ID id,
									_out_ XUSHORT *numParts  /* \XRPC OUT */ );
/*==========================================================================*/

/*==========================================================================*/
/** @brief	This function returns the part of quota type id of index
    @param[in] id     Quota type identifier
    @param[in] index  index of part
    @param[out] part Handle of the quota part
    @return #XSTATUS_OK    Upon successful completion.
	@return #XSTATUS_ERROR 
*/
PUBFUNC XSTATUS XQUOTA_GetPartHandleFromIndex(	_in_ XQUOTA_ID id,
												_in_ XUSHORT idx,
												_out_ XQUOTA_PART_HANDLE *part  /* \XRPC OUT */ );
/*==========================================================================*/

/*==========================================================================*/
/** @brief	This function converts size in KBs to approximate duration in seconds according to default average bitrate set
    @param[in] part 	part Handle of the quota part
    @param[in] size		size in kilo bytes to be converted to duration 
    @param[out] duration  The duration in seconds
    @return #XSTATUS_OK    Upon successful completion.
	@return #XSTATUS_ERROR
*/
PUBFUNC XSTATUS XQUOTA_UTILS_ConvertKBToSeconds(_in_ XQUOTA_PART_HANDLE part, 
												_in_ XULONG size,
										  		_out_ XDURATION* pDuration/* \XRPC OUT */);
/*===========================================================================*/

/*==========================================================================*/
/** @brief	This function converts duration given in seconds to size in KBs according to default average bitrate set
    @param[in] part 	part Handle of the quota part
    @param[in] duration  The duration in seconds to be converted to size in KBs
    @param[out] size		size in kilo bytes
    @return #XSTATUS_OK    Upon successful completion.
	@return #XSTATUS_ERROR
*/
PUBFUNC XSTATUS XQUOTA_UTILS_ConvertSecondsToKB(_in_ XQUOTA_PART_HANDLE part, 
												_in_ XDURATION duration,
										  		_out_ XULONG *pSize/* \XRPC OUT */);
/*===========================================================================*/

/*==========================================================================*/
/** @brief	This function returns the trigger time and program ID for the 
	nearest recording in the given view

    @param[in] hCatalog     Catalog view to search for the recording
    @param[in] eFlags		Search criteria flags
    @param[out] pNextProgID Pointer to the found program
    @param[out] pNextTriggerTime Trigger time for the found program

    @return #XSTATUS_OK    Upon successful completion.
	@return #XSTATUS_ERROR 

 	@see  XSCHED_TRIGGER_FLAGS
*/
PUBFUNC XSTATUS XSCHED_GetNextRecordingInfo (_in_ XCATHANDLE hCatalog,
											 _out_ XPROGRAM_ID *pNextProgID/* \XRPC OUT */,
											 _out_ XTIME *pNextTriggerTime/* \XRPC OUT */);

/*==========================================================================*/

/* @} */

#ifdef XTVSER_FEATURE_SIMULATE_DISK_CONFLICT
PUBFUNC XSTATUS XQUOTA_SetNetworkQuotaSize_PerDevice(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE logical_device_handle,
														_in_ XULONG network_quota_size,
														_in_ XQUOTA_PART_HANDLE network_part_handle);

#endif



#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_PSCHED_H_ */

