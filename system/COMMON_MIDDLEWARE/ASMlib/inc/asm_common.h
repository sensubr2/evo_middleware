/*
   Copyright (c) NDS Limited 2009
   P R O P R I E T A R Y  & C O N F I D E N T I A L
   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the license that you have entered into with NDS Limited.
   Use of this material without an express license from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#ifndef _ASM_COMMON_H_
#define _ASM_COMMON_H_

/** 
* @defgroup ASMCOMMON ASM Common Interface
* @addtogroup ASMCOMMON  
*		  This provides the ASM Common Interface, which declares common data types for different middlewares.
*		  The following component interface belongs to the Media Services Group, as described in the system architecture document.
*	  @{
*/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "systemlocator.h"
#include "systemtime.h"
#include "mcm_common.h"

#ifndef DISABLE_SFM_DEPENDENCY
#include "sfm_api.h"
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef uint32_t ASM_MCM_MEDIACONN_HANDLE;
typedef uint32_t ASM_MCM_MEDIACONN_TYPE;
typedef uint32_t ASM_MCM_MEDIACONN_ACTIVITY_TYPE;

/* To resove error: unknown type name 'PCAT_VIEW_OBJECT_ID in Evo */
typedef uint32_t PCAT_VIEW_OBJECT_ID;

#if 0
typedef ASM_MCM_MEDIACONN_HANDLE MCM_MEDIACONN_HANDLE;
typedef ASM_MCM_MEDIACONN_TYPE MCM_MEDIACONN_TYPE;
typedef ASM_MCM_MEDIACONN_ACTIVITY_TYPE MCM_MEDIACONN_ACTIVITY_TYPE;
#endif


#if 0
typedef uint32_t ASM_SFM_API_SESSION_HANDLE;
typedef ASM_SFM_API_SESSION_HANDLE SFM_API_SESSION_HANDLE;

typedef uint32_t ASM_SFM_API_REQUEST_HANDLE;
typedef ASM_SFM_API_REQUEST_HANDLE SFM_API_REQUEST_HANDLE;

typedef uint32_t ASM_SFM_API_SECTION_HANDLE;
typedef ASM_SFM_API_SECTION_HANDLE SFM_API_SECTION_HANDLE;
#endif

/** @brief The ASM component interface numbers. */
typedef enum ASM_COMMON_IF_TAG
{
	E_ASM_COMMON_IF_UNDEF = 0,

	E_ASM_COMMON_IF_ID,					/*!< @brief  ASM common interface id */
	E_ASM_COMMON_SESSION_IF_ID,			/*!< @brief  ASM session interface id */
	E_ASM_COMMON_PLAYLIST_IF_ID,			/*!< @brief  ASM playlist interface id */

	E_ASM_COMMON_IF_LAST
} ASM_COMMON_IF; 

/** @brief ASM status different values */
typedef enum ASM_COMMON_STAT_VAL_TAG
{
	E_ASM_COMMON_STATUS_VAL_OK = 0,
	E_ASM_COMMON_STATUS_VAL_FAILURE,
	E_ASM_COMMON_STATUS_VAL_NOT_READY,
	E_ASM_COMMON_STATUS_VAL_PARAM_ERROR,
	E_ASM_COMMON_STATUS_VAL_NOT_SUPPORTED,
	E_ASM_COMMON_STATUS_VAL_NOT_FOUND,
	E_ASM_COMMON_STATUS_VAL_LIST_IS_FULL,
	E_ASM_COMMON_STATUS_VAL_ALREADY_EXISTS,
	E_ASM_COMMON_STATUS_VAL_RANGE_VIOLATION,
	E_ASM_COMMON_STATUS_VAL_ASYNCHRONOUS,
	E_ASM_COMMON_STATUS_VAL_MEMORY_ALLOCATION_FAIL,
	E_ASM_COMMON_STATUS_VAL_MISSING_DATA,

	E_ASM_COMMON_STATUS_VAL_LAST
} ASM_COMMON_STAT_VAL;

/** @brief The API status defines */
#define ASM_COMMON_STATUS_OK				SYSTEM_MAKE_COMPONENT_STATUS( \
  ASM_COMP_ID, E_ASM_COMMON_IF_ID, SEVERITY_NONE, E_ASM_COMMON_STATUS_VAL_OK) 
										/*!< @brief Success status for ASM API */
#define ASM_COMMON_STATUS_FAILURE				SYSTEM_MAKE_COMPONENT_STATUS( \
  ASM_COMP_ID, E_ASM_COMMON_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_FAILURE)
										/*!< @brief General error status for ASM API */
#define ASM_COMMON_STATUS_NOT_READY			SYSTEM_MAKE_COMPONENT_STATUS( \
  ASM_COMP_ID, E_ASM_COMMON_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_NOT_READY)
										/*!< @brief The ASM is not initialized or is not ready yet */
#define ASM_COMMON_STATUS_INVALID_PARAMS	SYSTEM_MAKE_COMPONENT_STATUS( \
ASM_COMP_ID, E_ASM_COMMON_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_PARAM_ERROR)
										/*!< @brief The supplied parameters are invalid */
#define ASM_COMMON_STATUS_NOT_SUPPORTED	SYSTEM_MAKE_COMPONENT_STATUS( \
ASM_COMP_ID, E_ASM_COMMON_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_NOT_SUPPORTED)
										/*!< @brief Error for not supported feature */

#define ASM_COMMON_STATUS_ASYNCHRONOUS		SYSTEM_MAKE_COMPONENT_STATUS( \
ASM_COMP_ID, E_ASM_COMMON_IF_ID, SEVERITY_NONE, E_ASM_COMMON_STATUS_VAL_ASYNCHRONOUS)
										/*!< @brief Asynchronous status is returned. The function continues asynchronous execution */


/** @brief The Session API status defines */
#define ASM_COMMON_SESSION_STATUS_OK				SYSTEM_MAKE_COMPONENT_STATUS( \
  ASM_COMP_ID, E_ASM_COMMON_SESSION_IF_ID, SEVERITY_NONE, E_ASM_COMMON_STATUS_VAL_OK) 
										/*!< @brief Success status for ASM Session API */
#define ASM_COMMON_SESSION_STATUS_FAILURE				SYSTEM_MAKE_COMPONENT_STATUS( \
  ASM_COMP_ID, E_ASM_COMMON_SESSION_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_FAILURE)
										/*!< @brief General error status for ASM Session API */
#define ASM_COMMON_SESSION_STATUS_NOT_READY			SYSTEM_MAKE_COMPONENT_STATUS( \
  ASM_COMP_ID, E_ASM_COMMON_SESSION_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_NOT_READY)
										/*!< @brief The ASM Session is not initialized or is not ready yet */
#define ASM_COMMON_SESSION_STATUS_INVALID_PARAMS	SYSTEM_MAKE_COMPONENT_STATUS( \
ASM_COMP_ID, E_ASM_COMMON_SESSION_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_PARAM_ERROR)
										/*!< @brief The supplied parameters are invalid */

#define ASM_COMMON_SESSION_STATUS_NOT_SUPPORTED	SYSTEM_MAKE_COMPONENT_STATUS( \
ASM_COMP_ID, E_ASM_COMMON_SESSION_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_NOT_SUPPORTED)
										/*!< @brief Error for not supported feature */

#define ASM_COMMON_SESSION_STATUS_NOT_FOUND		SYSTEM_MAKE_COMPONENT_STATUS( \
ASM_COMP_ID, E_ASM_COMMON_SESSION_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_NOT_FOUND)
										/*!< @brief An entry is not found */

#define ASM_COMMON_SESSION_STATUS_LIST_IS_FULL		SYSTEM_MAKE_COMPONENT_STATUS( \
ASM_COMP_ID, E_ASM_COMMON_SESSION_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_LIST_IS_FULL)
										/*!< @brief Entry cann't be added - the list is full */

#define ASM_COMMON_SESSION_STATUS_ALREADY_EXISTS		SYSTEM_MAKE_COMPONENT_STATUS( \
ASM_COMP_ID, E_ASM_COMMON_SESSION_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_ALREADY_EXISTS)
										/*!< @brief Entity already exists */

#define ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL		SYSTEM_MAKE_COMPONENT_STATUS( \
ASM_COMP_ID, E_ASM_COMMON_SESSION_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_MEMORY_ALLOCATION_FAIL)
										/*!< @brief Memory cannot be allocated to perform a requested operation */

#define ASM_COMMON_SESSION_STATUS_NO_DATA_AVAILABLE		SYSTEM_MAKE_COMPONENT_STATUS( \
ASM_COMP_ID, E_ASM_COMMON_SESSION_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_NO_DATA_AVAILABLE)
										/*!< @brief No data available. */

#define ASM_COMMON_SESSION_STATUS_RANGE_VIOLATION		SYSTEM_MAKE_COMPONENT_STATUS( \
ASM_COMP_ID, E_ASM_COMMON_SESSION_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_RANGE_VIOLATION)
										/*!< @brief Boundaries of a range were violated */

/** @brief The Playlist API status defines */
#define ASM_COMMON_PLAYLIST_STATUS_OK				SYSTEM_MAKE_COMPONENT_STATUS( \
  ASM_COMP_ID, E_ASM_COMMON_PLAYLIST_IF_ID, SEVERITY_NONE, E_ASM_COMMON_STATUS_VAL_OK) 
										/*!< @brief Success status for ASM Playlist API */
#define ASM_COMMON_PLAYLIST_STATUS_FAILURE				SYSTEM_MAKE_COMPONENT_STATUS( \
  ASM_COMP_ID, E_ASM_COMMON_PLAYLIST_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_FAILURE)
										/*!< @brief General error status for ASM Playlist API */
#define ASM_COMMON_PLAYLIST_STATUS_NOT_READY			SYSTEM_MAKE_COMPONENT_STATUS( \
  ASM_COMP_ID, E_ASM_COMMON_PLAYLIST_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_NOT_READY)
										/*!< @brief The ASM Playlist is not initialized or is not ready yet */
#define ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS	SYSTEM_MAKE_COMPONENT_STATUS( \
ASM_COMP_ID, E_ASM_COMMON_PLAYLIST_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_PARAM_ERROR)
										/*!< @brief The supplied parameters are invalid */
#define ASM_COMMON_PLAYLIST_STATUS_NOT_SUPPORTED	SYSTEM_MAKE_COMPONENT_STATUS( \
ASM_COMP_ID, E_ASM_COMMON_PLAYLIST_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_NOT_SUPPORTED)
										/*!< @brief Error for not supported feature */
#define ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND		SYSTEM_MAKE_COMPONENT_STATUS( \
ASM_COMP_ID, E_ASM_COMMON_PLAYLIST_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_NOT_FOUND)
										/*!< @brief An entry is not found */
#define ASM_COMMON_PLAYLIST_STATUS_LIST_IS_FULL		SYSTEM_MAKE_COMPONENT_STATUS( \
ASM_COMP_ID, E_ASM_COMMON_PLAYLIST_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_LIST_IS_FULL)
										/*!< @brief Entry cann't be added - the list is full */
#define ASM_COMMON_PLAYLIST_STATUS_ALREADY_EXISTS		SYSTEM_MAKE_COMPONENT_STATUS( \
ASM_COMP_ID, E_ASM_COMMON_PLAYLIST_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_ALREADY_EXISTS)
										/*!< @brief Entity already exists */
#define ASM_COMMON_PLAYLIST_STATUS_MEMORY_ALLOCATION_FAIL		SYSTEM_MAKE_COMPONENT_STATUS( \
ASM_COMP_ID, E_ASM_COMMON_PLAYLIST_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_MEMORY_ALLOCATION_FAIL)
										/*!< @brief Memory cannot be allocated to perform a requested operation */
#define ASM_COMMON_PLAYLIST_STATUS_RANGE_VIOLATION		SYSTEM_MAKE_COMPONENT_STATUS( \
ASM_COMP_ID, E_ASM_COMMON_PLAYLIST_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_RANGE_VIOLATION)
										/*!< @brief Boundaries of a range were violated */
#define ASM_COMMON_PLAYLIST_STATUS_MISSING_DATA		SYSTEM_MAKE_COMPONENT_STATUS( \
ASM_COMP_ID, E_ASM_COMMON_PLAYLIST_IF_ID, SEVERITY_SEVERE, E_ASM_COMMON_STATUS_VAL_MISSING_DATA)
										/*!< @brief Some data is missing in playlist or metadata */

										

#define ASM_STATUS_OK          ASM_COMMON_STATUS_OK /* temporary define to avoid changes in MCM in WP409 */

/*===========================================================================*/
/*=================== ASM COMMON SESSION API ================================*/
/*===========================================================================*/

typedef usWord_t ASM_COMMON_SESSION_HANDLE;

#define ASM_COMMON_SESSION_HANDLE_INVALID			(0xFFFFFFFF)

/*===========================================================================*/
/**  @brief The callback function type, which will be called by ASM, on completion of session action.{ASYNC}
*
*  @param[in] hSession ASM session handle.
*  @param[in] nStatus 
*  @param[in] pUserData 
*  @retval #ASM_COMMON_SESSION_STATUS_OK if completed successfully, other status value if an error occurred.
*/
typedef void (*ASM_COMMON_SESSION_COMPLETION_CALLBACK) (ASM_COMMON_SESSION_HANDLE hSession, 
												 SYSTEM_STATUS nStatus, 
												 void* pUserData);

/*===========================================================================*/
/*=================== ASM COMMON PLAYLIST API ===============================*/
/*===========================================================================*/
typedef uint32_t ASM_COMMON_PLAYLIST_ENTRY_ID;

#define ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID		(0xFFFFFFFFU)

typedef uint32_t ASM_COMMON_PLAYLIST_POINT_FLAGS;

#define ASM_COMMON_PLAYLIST_POINT_FLAG_NONE				(0x00U)
#define ASM_COMMON_PLAYLIST_POINT_FLAG_PTS				(0x01U)
#define ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET		(0x02U)
#define ASM_COMMON_PLAYLIST_POINT_FLAG_PACKET			(0x04U)
#define ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET (0x08U) /* Indicates that m_nOffset value is estimated time offset */
/* Note: ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET and ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET can not be set simultaneously as true. */

typedef uint32_t ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAGS;

#define ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_NONE			(0x00U)
#define ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT		(0x01U)
#define ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT		(0x02U)

#define ASM_COMMON_BOL_OFFSET	(i64zero)										/*!< @brief Beginning of list offset */
#define ASM_COMMON_EOL_OFFSET	(i32_to_xint64_t(0x7FFFFFFF, 0xFFFFFFFFU))		/*!< @brief End of list offset */

/*!< @brief possible types of playlist item */ 
typedef enum _ASM_COMMON_PLAYLIST_ENTRY_TYPE_TAG
{
	E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_UNDEF = 0,		/*!< @brief invalid item */

	E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET,		/*!< @brief main asset item */
	E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION,		/*!< @brief substitution item */
	E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF,				/*!< @brief BOF item */
	E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_EOF,				/*!< @brief EOF item */

	E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_LAST
} ASM_COMMON_PLAYLIST_ENTRY_TYPE;

typedef enum _ASM_COMMON_SKIP_REASON
{
    E_ASM_COMMON_SKIP_REASON_NONE,
    E_ASM_COMMON_SKIP_REASON_MISSED_OR_TOOLATE,
    E_ASM_COMMON_SKIP_REASON_AD_NOT_FOUND,
    E_ASM_COMMON_SKIP_REASON_ATM_ERROR,	
    E_ASM_COMMON_SKIP_REASON_APPEND,	
    E_ASM_COMMON_SKIP_REASON_LIVE_CAMPAIGN,
    E_ASM_COMMON_SKIP_REASON_EXCEPTION,
    E_ASM_COMMON_SKIP_REASON_STREAM_EXCEPTION,
    E_ASM_COMMON_SKIP_REASON_GAP,
    E_ASM_COMMON_SKIP_REASON_LAST
}ASM_COMMON_SKIP_REASON;

/** @brief Info per playlist entry */ 
typedef struct _ASM_COMMON_PLAYLIST_ENTRY_DATA_TAG
{ 
	ASM_COMMON_PLAYLIST_ENTRY_ID	m_nEntryId;			/*!< @brief Playlist entry identifier */
	ASM_COMMON_PLAYLIST_ENTRY_TYPE	m_eEntryType;		/*!< @brief Playlist entry type*/
	SYSTEMLOCATOR_Handle			m_hLocator;			/*!< @brief System locator identifies a specific entity related to the playlist, 
														System locator handle will be equal to SYSTEMLOCATOR_NULL_HANDLE for main asset 
														(m_eEntryType equal to E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET) */
	uint32_t						m_nDuration;		/*!< @brief Duration of enrty in milliseconds. It can be equal to 0 if it is EOF, 
														BOF or Main asset without one of its borders */
	bool							m_bSkipped;			/*!< @brief the playlist entry was skipped and should not substituted */
    ASM_COMMON_SKIP_REASON          m_eSkipReason;      /*!< @brief skip reason. E_ASM_COMMON_SKIP_REASON_NONE if m_bSkipped=false. */
} ASM_COMMON_PLAYLIST_ENTRY_DATA;

/** @brief Transition Info */
typedef struct _ASM_COMMON_PLAYLIST_POINT_INFO_TAG
{ 
	xint64_t							m_nPTS;			
	xint64_t							m_nOffset; 			/*!< @brief Shrec time offset */
	xint64_t							m_nPacket;			/*!< @brief The value should not be used for any calculations by external clients */
	ASM_COMMON_PLAYLIST_POINT_FLAGS		m_nValidFlags;		/*!< @brief Points which parameters are valid in the structure */
} ASM_COMMON_PLAYLIST_POINT_INFO;

typedef struct _ASM_COMMON_TRANSITION_INFO_TAG
{ 
  ASM_COMMON_PLAYLIST_ENTRY_DATA m_BeforeTransitionEntryData;			/*!< @brief An entry before transition point in the absolute timeline, It is not related to the direction of the playback */
  ASM_COMMON_PLAYLIST_ENTRY_DATA m_AfterTransitionEntryData; 			/*!< @brief An entry after transition point in the absolute timeline, It is not related to the direction of the playback */
  ASM_COMMON_PLAYLIST_POINT_INFO m_BeforeTransitionEntryOutPoint;		/*!< @brief Out point before transition entry*/
  ASM_COMMON_PLAYLIST_POINT_INFO m_AfterTransitionEntryInPoint;			/*!< @brief In point of after transition entry*/
  ASM_COMMON_PLAYLIST_POINT_INFO m_StreamPoint;							/*!< @brief The stream point. It needed to know to which point on main asset corresponds this transition */
} ASM_COMMON_TRANSITION_INFO;

typedef struct _ASM_COMMON_PLAYLIST_ENTRY_INFO_TAG
{
	ASM_COMMON_PLAYLIST_ENTRY_DATA			m_EntryData;
	ASM_COMMON_PLAYLIST_POINT_INFO			m_InPoint;
	ASM_COMMON_PLAYLIST_POINT_INFO			m_OutPoint;
	ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAGS	m_nValidFlags;
}ASM_COMMON_PLAYLIST_ENTRY_INFO;

typedef enum _ASM_COMMON_VIEWING_EVENT_TYPE
{
	E_ASM_COMMON_VIEWING_EVENT_TYPE_NONE,

	E_ASM_COMMON_VIEWING_EVENT_TYPE_START,
	E_ASM_COMMON_VIEWING_EVENT_TYPE_STOP,
	E_ASM_COMMON_VIEWING_EVENT_TYPE_SPEED_CHANGE,
	E_ASM_COMMON_VIEWING_EVENT_TYPE_SKIPPED,
	E_ASM_COMMON_VIEWING_EVENT_TYPE_FORCED_SKIPPED,

	E_ASM_COMMON_VIEWING_EVENT_TYPE_LAST
}ASM_COMMON_VIEWING_EVENT_TYPE;
 
typedef struct ASM_COMMON_VIEWING_REPORT_INFO_
{ 
	int32_t					m_nSpeed; /* Speed of playback (Not valid for Live) */  
	xint64_t				m_nPosition; /* Position in the entry (Not valid for Live) */
	SYSTEMTIME_TIMEDATE		m_nEventTimeSeconds; /* SYSTEM time of the event in seconds */
	uint32_t				m_nEventMilli; /* Milliseconds of the event*/
}ASM_COMMON_VIEWING_REPORT_INFO;


typedef enum _ASM_COMMON_PLAYLIST_FETCH_STATUS
{
	E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE, /* initializer */
	
	E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE, /* entry and its data are available*/
	E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE, /* entry and its data are not available*/
	E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING, /* entry data exists, but is not processed yet*/
	E_ASM_COMMON_PLAYLIST_FETCH_STATUS_ERROR, /* An error occured while trying to receive information about the entry */

	E_ASM_COMMON_PLAYLIST_FETCH_STATUS_LAST /* Last value */
}ASM_COMMON_PLAYLIST_FETCH_STATUS;

typedef enum _ASM_COMMON_PLAYLIST_FETCH_DIRECTION
{
	E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_NONE,

	E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_FORWARD,
	E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_BACKWARD,

	E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_LAST
}ASM_COMMON_PLAYLIST_FETCH_DIRECTION;

/*===========================================================================*/
/**  @brief The callback function type, which will be called by ASM, when any transition point is created or updated.{ASYNC}
*
*  NOTE: the function will be called only when both entries of transition point are available
*
*  @param[in] hSession ASM session handle.
*  @param[in] nBeforeTransitionEntryID A before transition entry ID in absolute time line.
*  @param[in] nAfterTransitionEntryID An after transition entry ID in absolute time line.
*  @param[in] pUserData Contains a client specific data, which is opaque to ASM.
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*/
typedef void (*ASM_COMMON_PLAYLIST_UPDATED_LISTENER)(ASM_COMMON_SESSION_HANDLE hSession,
													 ASM_COMMON_PLAYLIST_ENTRY_ID nBeforeTransitionEntryID,
													 ASM_COMMON_PLAYLIST_ENTRY_ID nAfterTransitionEntryID,
													 const void* pUserData);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief The callback function type, which will be called by ASM, on completion of fetch action.{ASYNC}
*
*  @param[in] hSession ASM session handle.
*  @param[in] eFetchStatus One of possible fetch statuses 
*  @param[in] nStatus system error status 
*  @param[in] nCurrentEntryID Current entry ID - is relevant only for ASM_PLAYLIST_FetchStartingEntryIDAtPosition function
*  @param[in] pUserData Contains a client specific data, which is opaque to ASM.
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*/
typedef void (*ASM_COMMON_PLAYLIST_FETCH_LISTENER) (ASM_COMMON_SESSION_HANDLE hSession, 
													ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus, 
													SYSTEM_STATUS nStatus,
													ASM_COMMON_PLAYLIST_ENTRY_ID nCurrentEntryID,
													const void* pUserData);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief The callback function type, which will be called by ASM, on completion of playlist action.{ASYNC}
*
*  @param[in] hSession ASM session handle.
*  @param[in] nStatus system error status
*  @param[in] pUserData Contains a client specific data, which is opaque to ASM.
*  @retval #ASM_COMMON_PLAYLIST_STATUS_OK if completed successfully, other status value if an error occurred.
*/
typedef void (*ASM_COMMON_PLAYLIST_COMPLETION_CALLBACK) (ASM_COMMON_SESSION_HANDLE hSession, 
														 SYSTEM_STATUS nStatus, 
														 const void* pUserData);
/*===========================================================================*/

/* @} */

#endif      /* _ASM_COMMON_H_ */

