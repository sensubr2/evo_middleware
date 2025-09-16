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
 \Purpose: Catalog part of XTT037 interface for XTV Services
\*****************************************************************************/

#ifndef _X37_CTLG_H_
#define _X37_CTLG_H_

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
#include "tv_core.h"  /*  The middleware vendor provides tv_core.h to define the structures used for storing private data. */
#include "xtvser_comp_ids.h"   /* component ids to be used in error codes generation */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifndef XTVSER_FEATURE_PDL
#define XTVSER_CONFIG_37_PRE_PDL_COMPATIBILITY
#endif                                  /* XTVSER_FEATURE_PDL */

/*projects that need 4-bytes booking-strategy should define XTVSER_CONFIG_FULL_BOOKING_STRATEGY*/
#if !defined(XTVSER_FEATURE_PDL) && !defined(XTVSER_CONFIG_FULL_BOOKING_STRATEGY)
#define XTVSER_CONFIG_OBSOLETE_BOOKING_STRATEGY
#endif                                  /* XTVSER_FEATURE_PDL */

/*****************************************************************************/
/** @addtogroup xtv_error_codes */
/* @{ */
/* values up to 20 are reserved for general errors in xtvtypes.h */
#define XSTATUS_SKIP_POINT_ERROR      ((XSTATUS)20)   /*!< @brief The function failed because of skip point related error. */
#define XSTATUS_RECS_FAIL             ((XSTATUS)24)   /*!< @brief The function failed because there was no such record in the DB */
#define XSTATUS_NO_SKIP_POINT         ((XSTATUS)26)   /*!< @brief The function failed because it couldn't find a skip point. */
#define XSTATUS_CANT_DEL              ((XSTATUS)32) /*!< @brief The function failed because it cannot perform deletion. */
#define XSTATUS_CANT_SET_PROP         ((XSTATUS)33) /*!< @brief The function failed because the property cannot be set*/
#define XSTATUS_WAIT_STOP_RECORD      ((XSTATUS)34) /*!< @brief The function failed because it cannot delete until recording stops*/
#define XSTATUS_WAIT_STOP_PLAY        ((XSTATUS)35) /*!< @brief The function failed because it cannot delete until playback stops*/
#define XSTATUS_IN_TRANSITION         ((XSTATUS)46) /*!< @brief The function failed because it accessed an entity in transition. */
#define XSTATUS_NOT_SUPPORTED         ((XSTATUS)48) /*!< @brief The function failed because the feature requested is not supported in this project. */
#define XSTATUS_PROP_UNINIT  		  ((XSTATUS)70)  /*!< @brief The function failed because it attempted to access an uninitialized property. */

#define XSTATUS_FILE_GET_SIZE_FAIL ((XSTATUS)100) /*!< @brief can't receive file size */
#define XSTATUS_FILE_OPEN_FAIL     ((XSTATUS)101) /*!< @brief can't open file   */
#define XSTATUS_FILE_DELETE_FAIL   ((XSTATUS)102) /*!< @brief can't delete file */
#define XSTATUS_FILE_RENAME_FAIL   ((XSTATUS)103) /*!< @brief can't rename file */
#define XSTATUS_FILE_WRITE_FAIL    ((XSTATUS)104) /*!< @brief can't write to file  */
#define XSTATUS_FILE_READ_FAIL     ((XSTATUS)105) /*!< @brief can't read from file */
#define XSTATUS_FILE_CLOSE_FAIL    ((XSTATUS)106) /*!< @brief can't close file  */
#define XSTATUS_FILE_FLUSH_FAIL    ((XSTATUS)107) /*!< @brief can't flush */
#define XSTATUS_FILE_SEEK_FAILED   ((XSTATUS)108) /*!< @brief can't seek  */
/* @} */

/** @addtogroup x37_module_error_values */
/* @{ */
/* Module-specific error codes section */

/* XDB error codes */
#define DB_ERR_HANDLE_FAIL            X_ERR_CREATE(_COMP_ID_XDB,XSTATUS_HANDLE_FAIL,"")  /*!< @brief The DB function failed because
																								there were not enough handles available. */
#define DB_ERR_NO_REC                 X_ERR_CREATE(_COMP_ID_XDB,XSTATUS_RECS_FAIL,"")  /*!< @brief The DB function failed because
																		it was given a handle which doesn't refer to an existing DB entry. */
#define DB_WARN_NO_MATCH              X_WARN_CREATE(_COMP_ID_XDB,XSTATUS_NO_MATCH,"") /*!< No match found in the DB for the search function. */

#define XDB_ERR_GET_SIZE_FAILED       X_ERR_CREATE(_COMP_ID_XDB,XSTATUS_FILE_GET_SIZE_FAIL,"") /*!< @brief DB failed to get file size. */
#define XDB_ERR_OPEN_FAILED			  X_ERR_CREATE(_COMP_ID_XDB,XSTATUS_FILE_OPEN_FAIL,"")    /*!< @brief DB failed to open file. */
#define XDB_ERR_DELETE_FAILED		  X_ERR_CREATE(_COMP_ID_XDB,XSTATUS_FILE_DELETE_FAIL,"")  /*!< @brief DB failed to delete file. */
#define XDB_ERR_RENAME_FAILED		  X_ERR_CREATE(_COMP_ID_XDB,XSTATUS_FILE_RENAME_FAIL,"")  /*!< @brief DB failed to rename file. */
#define XDB_ERR_WRITE_FAILED		  X_ERR_CREATE(_COMP_ID_XDB,XSTATUS_FILE_WRITE_FAIL,"")  /*!< @brief DB failed to write to file. */
#define XDB_ERR_READ_FAILED			  X_ERR_CREATE(_COMP_ID_XDB,XSTATUS_FILE_READ_FAIL,"")   /*!< @brief DB failed to read from file. */
#define XDB_ERR_CLOSE_FAILED		  X_ERR_CREATE(_COMP_ID_XDB,XSTATUS_FILE_CLOSE_FAIL,"")  /*!< @brief DB failed to close file. */
#define XDB_ERR_FLUSH_FAILED		  X_ERR_CREATE(_COMP_ID_XDB,XSTATUS_FILE_FLUSH_FAIL,"")  /*!< @brief DB failed to flush file. */
#define XDB_ERR_SEEK_FAILED			  X_ERR_CREATE(_COMP_ID_XDB,XSTATUS_FILE_SEEK_FAILED,"")  /*!< @brief DB failed to perform seek
																								operation on a file. */
#define XDB_ERR_INVALID_PARAMS		  X_ERR_CREATE(_COMP_ID_XDB,XSTATUS_INVALID_PARAMS,"")  /*!< @brief DB failed due to invalid parameters given to it. */

/* XINFO error codes */
#define XINFO_ERR_SKIP_POINT          X_ERR_CREATE(_XINFO_MODULE,XSTATUS_SKIP_POINT_ERROR,"") /*!< @brief The XINFO function failed because
																							 a non-existing skip point index was given. */
#define XINFO_ERR_NO_SUCH_PROG        X_ERR_CREATE(_XINFO_MODULE,XSTATUS_NO_SUCH_PROG,"")  /*!< @brief The XINFO search function failed because
																							it couldn't find a program as requested. */

#define XINFO_WARN_NO_MATCH           X_WARN_CREATE(_XINFO_MODULE,XSTATUS_NO_MATCH,"")  /*!< @brief The XINFO search function failed because
																						it coudln't find a program matching search criteria. */
#define XINFO_WARN_NO_SKIP_POINT      X_WARN_CREATE(_XINFO_MODULE,XSTATUS_NO_SKIP_POINT,"")   /*!< @brief The XINFO skip point function failed
																							 to find a skip point. */


/* XCATALOG error codes */
#define XCATALOG_ERR_INVALID_PARAMS        X_ERR_CREATE(_COMP_ID_XCATALOG,XSTATUS_INVALID_PARAMS,"") /*!< @brief The catalog function failed because
																										of invalid parameters */
#define XCATALOG_ERR_NULL_POINTER          X_ERR_CREATE(_COMP_ID_XCATALOG,XSTATUS_NULL_POINTER,"") /*!< @brief The catalog function failed because
																										a null pointer was given. */
#define XCATALOG_ERR_DB_FULL               X_ERR_CREATE(_COMP_ID_XCATALOG,XSTATUS_LIST_FULL,"") /*!< @brief The catalog add item function failed because
																									its database is full */
#define XCATALOG_ERR_CANT_SET_PROP         X_ERR_CREATE(_COMP_ID_XCATALOG,XSTATUS_CANT_SET_PROP,"") /*!< @brief The catalog function for setting property
																								failed because the property cannot be set */
#define XCATALOG_ERR_PROP_UNINIT           X_ERR_CREATE(_COMP_ID_XCATALOG,XSTATUS_PROP_UNINIT,"") /*!< @brief The catalog function for retrieving property
																								failed because the property was not initialized */
#define XCATALOG_ERR_PROGRAM_IN_TRANSITION X_ERR_CREATE(_COMP_ID_XCATALOG,XSTATUS_IN_TRANSITION,"") /*!< @brief  XCATALOG_StartProcess() function failed
																									because the program is already in temp state */
#define XCATALOG_ERR_CANT_ALLOCATE		   X_ERR_CREATE(_COMP_ID_XCATALOG,XSTATUS_NOT_AVAILABLE,"") /*!< @brief	cant allocate as none of the property bags are free */

#define XCATALOG_WARN_WAIT_STOP_RECORD      X_WARN_CREATE(_COMP_ID_XCATALOG,XSTATUS_WAIT_STOP_RECORD,"") /*!< @brief   XCATALOG_CommitDeleteItem() failed
																						because it needs to wait for the program to stop recording*/
#define XCATALOG_WARN_WAIT_STOP_PLAY        X_WARN_CREATE(_COMP_ID_XCATALOG,XSTATUS_WAIT_STOP_PLAY,"") /*!< @brief   XCATALOG_CommitDeleteItem() failed
																						because it needs  to wait for the program to stop playing*/
#define XCATALOG_WARN_PROGRAM_ALREADY_EXIST X_WARN_CREATE(_COMP_ID_XCATALOG,XSTATUS_PROGRAM_EXIST,"") /*!< @brief XCATALOG_FinishProcess() was called for
																								a new event that already exists in the catalog. */
#define XCATALOG_WARN_DIDNT_FIND_BY_ID        XINFO_WARN_NO_MATCH  /*!< @brief XCATALOG_FindById() couldn't find the program. */
#define XCATALOG_WARN_DIDNT_FIND_BY_REF			XINFO_WARN_NO_MATCH /*!< @brief The catalog search by locator function couldn't find the program. */
#define XCATALOG_WARN_WAIT_STOP_CONVERSION	X_WARN_CREATE(_COMP_ID_XCATALOG,XSTATUS_WAIT_STOP_CONVERSION,"")/*!< @brief   XCATALOG_CommitDeleteItem() failed
																								because it needs to wait for the PECM conversion to stop*/
#define XCATALOG_WARN_NOT_SUPPORTED         X_WARN_CREATE(_COMP_ID_XCATALOG,XSTATUS_NOT_SUPPORTED,"")/*!< @brief The catalog doesn't support
																								this feature in this configuration.*/
#define XCATALOG_WARN_MAX_LIMIT_REACHED     X_WARN_CREATE(_COMP_ID_XCATALOG,XSTATUS_OVER_SIZE,"")/*!< @brief Maximum allowed limit on  transcodebookings
																								per record has reached. */

/* @} */


/*****************************************************************************/
/* XTV Services notifications section */
/** @addtogroup x37_notify_types */
/* @{ */
#define     E_XCATALOG_NOTIFY_PROGRAM_DELETED ((XNOTIFY_TYPE)360)    /*!< @brief A program has been deleted from the catalog.
                                                  @id The program that was deleted from the catalog.
                                                  @payload #XBOOL - Whether the program data has been deleted from the
                                                  catalog.
                                                  XFALSE - The deleted program was not deleted yet, and can be accessed.
                                                  via the client's callback function.
                                                  XTRUE - The deleted program no longer exists.
												  @group #F_XCLIENT_MSG_GROUP_CATALOG_DELETE   */
#define     E_XCATALOG_NOTIFY_PROGRAM_ADDED ((XNOTIFY_TYPE)361)            /*!< @brief A program has been added to the catalog
												  	@id The program that was added.
												  	@payload No additional information.
												 	@group #F_XCLIENT_MSG_GROUP_CATALOG_ADD   */
#define     E_XCATALOG_NOTIFY_PROGRAM_UPDATED ((XNOTIFY_TYPE)362)          /*!< @brief A program has been updated in the catalog.
												  	@id The program that was updated in the catalog.
												  	@payload The number of the property that was changed.
												 	@group #F_XCLIENT_MSG_GROUP_CATALOG_UPDATE   */
#define     E_XCATALOG_NOTIFY_PROGRAM_RECORD_START ((XNOTIFY_TYPE)370)  /*!< @brief A program has started recording.
													 @id The program that started recording
												 	 @payload No additional information
									   	 			 @group #F_XCLIENT_MSG_GROUP_CATALOG_RECORD   */
#define     E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP ((XNOTIFY_TYPE)371)         /*!< @brief A program has stopped recording.
													 @id The program that stopped recording.
												 	 @payload No additional information.
									   	 			 @group #F_XCLIENT_MSG_GROUP_CATALOG_RECORD   */
#define     E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL ((XNOTIFY_TYPE)372)         /*!< @brief A program has failed recording.
													 @id The program that failed to record.
												 	 @payload The reason for the failure, taken from #XRECORD_REASON enumeration.
									   	 			  @group #F_XCLIENT_MSG_GROUP_CATALOG_RECORD   */
#define     E_XCATALOG_NOTIFY_PROGRAM_REMINDER ((XNOTIFY_TYPE)380)      /*!< @brief The time has passed the time set for a program reminder.
													 @id The program whose reminder has arrived.
												 	 @payload No additional information
									   	 			 @group #F_XCLIENT_MSG_GROUP_CATALOG_REMINDER  */
#define     E_XCATALOG_NOTIFY_PROGRAM_AUTOTUNE_START ((XNOTIFY_TYPE)381)     /*!< @brief A program has reached the time set to auto-tune
													 @id The program whose autotune time has arrived.
												 	 @payload No additional information
									   	 			 @group #F_XCLIENT_MSG_GROUP_CATALOG_AUTOTUNE  */
#define     E_XCATALOG_NOTIFY_PROGRAM_AUTOTUNE_STOP ((XNOTIFY_TYPE)382)      /*!< @brief A program booked for auto-tune has reached its end time
													 @id The program whose end time has arrived.
												 	 @payload No additional information
									   	 			 @group #F_XCLIENT_MSG_GROUP_CATALOG_AUTOTUNE  */
#define     E_XCATALOG_NOTIFY_PROPERTY_SET_UPDATED ((XNOTIFY_TYPE)383)/* Set of properties where changed on changing the event from reminder to record
                                                      @id The program whose set of properties has ben changed.
												 	 @payload No additional information
									   	 			 @group #F_XCLIENT_MSG_GROUP_CATALOG_PROPERTY_SET_CHANGED  */

/* @} */
/*****************************************************************************/
/*****************************************************************************/
/* XCATALOG definitions section */
/** @addtogroup x37_catalog_operations */
/* @{ */

/** @brief catalog handle
*/
/* Version string */
#define X37_CTLG_VERSION "X37_CTLG (A) XX.YY.ZZ"  /*!< @brief API version string. Can be used by clients in their "what.com" strings so that integrators can
								verify compatibility.*/

typedef void    *XCATHANDLE;

#define XCATHANDLE_ILLEGAL       ((XCATHANDLE) 0) /*!< @brief illegal catalog handle value */
 /* @} */


/** @addtogroup x37_catalog_prog_operations  */
/* @{ */

/** @brief catalog program handle */
typedef XUSHORT     XPROGHANDLE;

#define XPROGHANDLE_ILLEGAL     ((XPROGHANDLE) 0xFFFFFFFF)  /*!< @brief illegal program handle value */

#define XPROFILE_ID_ILLEGAL (0xFF)

#define XTRANSCODE_SIGNUP_ID_ILLEGAL (0)

#define XSERIES_ID_ILLEGAL (0)

/* @} */
#define MAX_LANG_NAME_LENGTH    4

typedef enum _XCATALOG_SAVE_FROM_RB_EXTENT
{
	E_XCATALOG_SAVE_FROM_RB_EXTENT_NONE = 0, /*!< @brief no part of the event will be saved from RB*/
	E_XCATALOG_SAVE_FROM_RB_EXTENT_FULL, 	/*!< @brief event will be fully saved from RB*/
	E_XCATALOG_SAVE_FROM_RB_EXTENT_SECTION, /*!< @brief only part of the event will be saved from RB*/

	E_XCATALOG_SAVE_FROM_RB_EXTENT_LAST	 /* dummy - last enum value */
}XCATALOG_SAVE_FROM_RB_EXTENT;

#define XCATALOG_MAX_CONVERT_ITEM_PARAMS 		   2
typedef XULONG XCATALOG_CONVERT_ITEM_PARAMS_HANDLE ;

typedef enum _XCATALOG_CONVERT_ITEM_TYPE
{
	E_XCATALOG_CONVERT_ITEM_TYPE_USER_RECORD =0,
	E_XCATALOG_CONVERT_ITEM_TYPE_CIMP,
	E_XCATALOG_CONVERT_ITEM_TYPE_PUSH,
	E_XCATALOG_CONVERT_ITEM_TYPE_LAST
}XCATALOG_CONVERT_ITEM_TYPE ;
/*
Parameters
Input params_handle -Pointer to parameter bag handle
Output params_handle -Handle to parameter bag

Return Value
XSTATUS_OK if successful
XCATALOG_ERR_CANT_ALLOCATE in case that XCATALOG_MAX_CONVERT_ITEM_PARAMS objects have been created and not released
XSTATUS_ERROR otherwise


*/
PUBFUNC XSTATUS XCATALOG_ConvertItemCreateParams(_in_out_ XCATALOG_CONVERT_ITEM_PARAMS_HANDLE  *params_handle);
/*
Input parameters
params_handle - Parameter bag handle created by calling XCATALOG_ConvertItemCreateParams
plocator - Pointer to target locator

Return Parameter
XSTATUS_OK if successful
XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS XCATALOG_ConvertItemSetLocator(_in_ XCATALOG_CONVERT_ITEM_PARAMS_HANDLE params_handle, _in_ XLOCATOR *plocator);
/*
Input parameter
params_handle - Parameter bag handle created by calling XCATALOG_ConvertItemCreateParams
Return Value
XSTATUS_OK if successful
XCATALOG_ERR_INVALID_PARAMS if the parmas_handle doesn't exist
XSTATUS_ERROR otherwise
*/

PUBFUNC XSTATUS XCATALOG_ConvertItemReleaseParams(_in_ XCATALOG_CONVERT_ITEM_PARAMS_HANDLE  params_handle);

/*
Input parameters
cat_handle - Catalog handle
prog_handle- Program handle
params_handle - Handle to parameter bag which is filled in with required input parameters
from_item_type - Current item type, one of XCATALOG_CONVERT_ITEM_TYPE
to_item_type - Target item type, one of XCATALOG_CONVERT_ITEM_TYPE values

Return Value
XSTATUS_OK if successful
XSTATUS_DISK_FULL if the conversion involves item movement to a different quota and there is no sufficient space on that quota
Otherwise other XSTATUS errors
*/
PUBFUNC XSTATUS XCATALOG_ConvertItem(_in_  XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _in_ XCATALOG_CONVERT_ITEM_PARAMS_HANDLE  params_handle, _in_ XCATALOG_CONVERT_ITEM_TYPE  from_item_type, _in_ XCATALOG_CONVERT_ITEM_TYPE to_item_type);

/** @addtogroup x37_catalog_operations  */
/* @{ */

#ifdef XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE
    #define XCATALOG_MAX_SIZE (XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE)    /*!< @brief maximum number of programs in a catalog. Defined via project defines.*/
#else
    #define XCATALOG_MAX_SIZE (1000)                                       /*!< @brief maximum number of programs in a catalog.*/
#endif /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */

#ifdef CONFIG_PROJECT_XTRANSCODE_MAX_ENTRIES
    #define TRANSCODE_DB_MAX_RECORDS (CONFIG_PROJECT_XTRANSCODE_MAX_ENTRIES) /* Maximum no of records supported for Transcode DB. Defined via project defines.*/
#else
    #define TRANSCODE_DB_MAX_RECORDS (1000)                                      /* Maximum no of records supported for Transcode DB.*/
#endif /* CONFIG_PROJECT_XTRANSCODE_MAX_ENTRIES */

#define XCATALOG_MAX_HANDLE_DESC_NAME (20) /*!< @brief Maximum length of description names for handles in the catalog */

#define XCATALOG_MAX_SAME_FILE_NAME_ITEMS	64 /*!< @brief Max allowed items of the same file name */

typedef XULONG DELETE_CONFIRMATION_CB_HANDLE; /* @brief Handle for delete confirmation callback */

#define DELETE_CONFIRMATION_CB_HANDLE_ILLEGAL     ((DELETE_CONFIRMATION_CB_HANDLE) (0xFFFFFFFF))  /*!< @brief illegal delete-confirmation callback handle value */

/* @} */

/** @addtogroup x37_catalog_search_operations  */
/* @{ */
#define XCATALOG_MAX_SAME_REF_ITEMS	8 /*!< @brief Max allowed items of the same event reference */

#define XCATALOG_MAX_SAME_IP_PROGRAM_LOC_ITEMS 8 /*!< @brief Max allowed items of the same IP_PROGRAM locator */

#define XCATALOG_MAX_SAME_DEST_RECORDINGS	8 /*!< @brief Maximum number of allowed foreground recordings for the same destination. */

#define XCATALOG_MAX_SAME_PPVID_PROGRAM_ITEMS 50 /*!< @brief Max allowed items of the same ppv ID in catalog*/

/* @} */

/** @addtogroup x37_catalog_data_operations  */
/* @{ */
#define XCATALOG_REASON_TEXT_LIVE_STRING	"LIVE" /*!< @brief String representing the live job in the #E_XCATALOG_PROP_REASON_TEXT property string. */

#define XCATALOG_REASON_TEXT_SEPARATOR	"^" /*!< @brief String representing the separator in the #E_XCATALOG_PROP_REASON_TEXT property string. */
/* @} */

/*****************************************************************************/
/** @addtogroup x37_catalog_props  */
/* @{ */
/**@brief catalog properties */
typedef int XCATALOG_PROP;

#define XCATALOG_PROP_ILLEGAL		((XCATALOG_PROP) (-1))  /*!< @brief illegal property ID value */

/* Catalog properties. Only generic properties belong here. */
#define 	E_XCATALOG_PROP_PROGRAM_ID ((XCATALOG_PROP)0)		/*!< @brief @generic program unique identifier produced by DB.
										  						@prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_LOCATOR_EVENT ((XCATALOG_PROP)1)		/*!< @brief @generic the event locator (reference to the event within the broadcast stream.
										  @prop_type #XDATA, max size = sizeof(#XLOCATOR_EVENT) */
#define 	E_XCATALOG_PROP_START_TIME ((XCATALOG_PROP)2)		/*!< @brief @generic scheduled start time of program (seconds in UTC).
										  @prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_DURATION ((XCATALOG_PROP)3)		/*!< @brief @generic scheduled duration of program (milliseconds).
										  @prop_type numeric, size: #XLONG */
#define 	E_XCATALOG_PROP_START_TIME_EXTENSION ((XCATALOG_PROP)4)		/*!< @brief @generic Extension (milliseconds) added to the start time of the event,
												  	considered part of its body.
										  			@prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_END_TIME_EXTENSION ((XCATALOG_PROP)5)			/*!< @brief @generic Extension (milliseconds) added to the start time of the event,
												  	considered part of its body.
										 			@prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_TEMP_REX ((XCATALOG_PROP)6)			/*!< @brief @generic Whether current program recording extension are to be regarded as temporary
										 	@prop_type #XBOOL*/
#ifdef RECORD_EXTENSIONS
#define 	E_XCATALOG_PROP_START_TIME_EXTENDED ((XCATALOG_PROP)7)	/*!< @brief @generic Start time including start record extension
										 			@prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_DURATION_EXTENDED ((XCATALOG_PROP)8)		/*!< @brief @generic Duration including start and end record extensions
										 			@prop_type numeric, size: #XULONG */
#else
#define 	E_XCATALOG_PROP_START_TIME_EXTENDED E_XCATALOG_PROP_START_TIME	/*!< @brief @generic Start time including start record extension
										 			@prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_DURATION_EXTENDED E_XCATALOG_PROP_DURATION		/*!< @brief @generic Duration including start and end record extensions
										 			@prop_type numeric, size: #XULONG */
#endif /* RECORD_EXTENSIONS */
#define 	E_XCATALOG_PROP_RECORD_TIME ((XCATALOG_PROP)9)		/*!< @brief @generic The accurate time when program started (seconds in UTC).
										  @prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_DURATION_REAL ((XCATALOG_PROP)10)		/*!< @brief @generic The accurate duration, how long program lasted (milliseconds).
										  @prop_type numeric, size: #XLONG */
#define 	E_XCATALOG_PROP_EIT_START_OFFSET  ((XCATALOG_PROP)11)	/*!< @brief @generic The offset within the file where the event started, according to broadcast
										  information (milliseconds).
										  @prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_EIT_END_OFFSET  ((XCATALOG_PROP)12)	/*!< @brief @generic The offset within the file where the event ended, according to broadcast
										  information (milliseconds).
										  @prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_LOCAL_START_TIME ((XCATALOG_PROP)13) 	/*!< @brief @generic Scheduled start time of program (seconds in local time).
										  @prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_LOCAL_RECORD_TIME ((XCATALOG_PROP)14)	/*!< @brief @generic The accurate time when program started (seconds in local time).
										  @prop_type numeric, size: #XULONG */

#define 	E_XCATALOG_PROP_RECORD_REASON ((XCATALOG_PROP)16)		/*!< @brief @generic The reasons for recording success/failure or partial (see #XRECORD_REASON enum).
										  @prop_type numeric, size: #XULONG */

#define 	E_XCATALOG_PROP_PRIORITY ((XCATALOG_PROP)17)		/*!< @brief @generic The priority of the program in case of dynamic tuner conflict, exact values should be
									  		defined per project
										  	@prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_BOOKING_CLIENT_ID ((XCATALOG_PROP)18)	/*!< @brief @generic The ID of the client that owns the event, by default, set to the booking client.
										  @prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_CLIENT_BITS ((XCATALOG_PROP)19)		/*!< @brief @generic Private bits, defined and managed by the owning client.
										  @prop_type numeric, size: #XUSHORT */

#define 	E_XCATALOG_PROP_PROGRAM_SIZE_KB ((XCATALOG_PROP)20)	/*!< @brief @generic The size the program occupies in disk (in KB).
										  @prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_DISK_QUOTA_ID ((XCATALOG_PROP)21)		/*!< @brief @generic The ID of the program's disk quota. XCATALOG_ERR_CANT_SET_PROP will be returned
										  when attempting to set the quota, if the quota doesn't exist or does not have enough free space
										  to contain the content recorded for the event.
										  @prop_type numeric, size: #XULONG */

#define 	E_XCATALOG_PROP_COPY ((XCATALOG_PROP)22)			/*!< @brief @generic Whether the program is set to be copied to VCR.
										  @prop_type #XBOOL */
#define 	E_XCATALOG_PROP_COPY_INDEX ((XCATALOG_PROP)23)		/*!< @brief @generic The index of the event in the list of events to be copied.
										  @prop_type numeric, size: #XUCHAR */
#define 	E_XCATALOG_PROP_COPIED ((XCATALOG_PROP)24)			/*!< @brief @generic Whether the program was copied to VCR.
										  @prop_type #XBOOL*/

#define 	E_XCATALOG_PROP_VIEWED ((XCATALOG_PROP)25)			/*!< @brief @generic Whether the program was viewed from the disk.
										  @prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_KEEP ((XCATALOG_PROP)26)			/*!< @brief @generic Whether the program is marked to be kept in case of a disk conflict
										  @prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_TAPING_ALLOWED ((XCATALOG_PROP)27)		/*!< @brief @generic Whether the program may be taped to VCR.
										  @prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_CA_VIEWED ((XCATALOG_PROP)28)		/*!< @brief @generic Whether an IPPV program has been viewed (i.e. the viewer will be charged). This is relevant only for purchased
									  		IPPVs.
										 	@prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_SCHEDULE_CHANGED ((XCATALOG_PROP)29)	/*!< @brief @generic Whether the program schedule had been changed since the time it was booked.
										  @prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_CANCELLED ((XCATALOG_PROP)30)	/*!< @brief @DTV Whether the program had been cancelled by the viewer.
										@prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_PLAYING ((XCATALOG_PROP)31)	/*!< @brief @generic Whether program is currently playing
										 @prop_type #XBOOL*/
#define  	E_XCATALOG_PROP_DISAPPEARED ((XCATALOG_PROP)32)	/*!< @brief @generic Whether the program has disappeared from the schedule. This property is relevant only
											for booked programs.
										  	@prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_STRATEGY_RECORD ((XCATALOG_PROP)33)	/*!< @brief @generic Whether the event is set for recording.
										  		@prop_type #XBOOL*/
#define     E_XCATALOG_PROP_STRATEGY_FOREGROUND ((XCATALOG_PROP)34) /*!< @brief @generic Whether the event is set for recording as a foreground recording. Meaning,
												whether the event may be shared with live viewing or not. Event that has this property
												turned on, means that it is allowed to share with live viewing, but it may not be
												actually shared with live viewing.
										  		@prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_STRATEGY_REMIND ((XCATALOG_PROP)35)	/*!< @brief @generic Whether a reminder is set for the event.
										  		@prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD ((XCATALOG_PROP)36) /*!< @brief @generic Whether the event is a software download event.
										  				@prop_type #XBOOL */
#define 	E_XCATALOG_PROP_STRATEGY_LINK ((XCATALOG_PROP)37)		/*!< @brief @generic Whether the event is set for linking (using EIT link mechanism).
										 		 @prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_STRATEGY_RESUME ((XCATALOG_PROP)38)	/*!< @brief @generic Whether an already recorded event which did not end is set for resuming.
										  		@prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_EVENT_NAME ((XCATALOG_PROP)39)		/*!< @brief @generic The name of the program
										  @prop_type string, max size = #MW_MAX_EVENT_NAME */
#define 	E_XCATALOG_PROP_EXT_EVENT_DESCR ((XCATALOG_PROP)40)	/*!< @brief @generic The program's synopsis.
										  		@prop_type string, max size = #MW_MAX_EVENT_SYNOPSIS */
#define 	E_XCATALOG_PROP_LOGICAL_CHANNEL ((XCATALOG_PROP)41) 	/*!< @brief @generic The program's logical channel number.
										  		@prop_type numeric, size: #XUSHORT */
#define 	E_XCATALOG_PROP_CHANNEL_NAME ((XCATALOG_PROP)42)		/*!< @brief @generic The program's channel name.
										  	@prop_type string, max size = #MW_MAX_EVENT_NAME */
#define 	E_XCATALOG_PROP_SHOW_ITEM ((XCATALOG_PROP)43)		/*!< @brief @generic Whether to show this item to the viewer.
										  	@prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_INFO_NAME ((XCATALOG_PROP)44)		/*!< @brief @generic Visual information.
										  	@prop_type string, max size = #MW_MAX_EVENT_SYNOPSIS */
#define 	E_XCATALOG_PROP_LAST_POSITION ((XCATALOG_PROP)45)		/*!< @brief @generic The position in which the last playback of the program was stopped (in milliseconds).
										  	@prop_type numeric, size: #XULONG */
#define     E_XCATALOG_PROP_IS_EVENT_TRACKED ((XCATALOG_PROP)46) /*!< @brief @generic Are the event movement across schedule tracked via Series Link mechansim
									   		 (e.g. a child event)
										  	@prop_type #XBOOL*/
#define    	E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE ((XCATALOG_PROP)47) 	/*!< @brief @generic Is the conflict info available (e.g. duration)
										  				@prop_type #XBOOL*/
#define     E_XCATALOG_PROP_REMINDER_SHOWN ((XCATALOG_PROP)48) /*!< @brief @generic Allows different PSC clients to mark the reminder as handled by the client
											(e.g. shown to the user), exact implentation is per project.
										  	@prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_IPPV ((XCATALOG_PROP)49)			/*!< @brief @generic Whether the program is an IPPV event.
										  	@prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_OPPV ((XCATALOG_PROP)50)			/*!< @brief @generic Whether the program is an OPPV event.
										  @prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_CA_SERV_DATA ((XCATALOG_PROP)51)		/*!< @brief @generic The CA_RECORD_HANDLE received from the Verifier when an IPPV event is purchased.
										  		@prop_type data, Max size = #XCA_SERV_DATA_MAX_LEN */
#define 	E_XCATALOG_PROP_CA_SERV_DATA_LENGTH ((XCATALOG_PROP)52)	/*!< @brief @generic The actual length of property #E_XCATALOG_PROP_CA_SERV_DATA
										  			@prop_type numeric, size: #XUSHORT */
#define 	E_XCATALOG_PROP_RENTAL_PERIOD ((XCATALOG_PROP)53)		/*!< @brief @generic The rental period; how long the PPV is available for playback(seconds).
										  		currently managed by the EPG.
										  		@prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_EXPIRATION_TIME ((XCATALOG_PROP)54)   	/*!< @brief @generic The expiration date, i.e. when the content should be deleted (in seconds in UTC).
										  		@prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_PURCHASE_PACKETS ((XCATALOG_PROP)55)	/*!< @brief @generic The purchase packets for this event
										  		@prop_type data, max size = #MW_MAX_PURCHASE_DATA_SIZE */
#define 	E_XCATALOG_PROP_PURCHASE_PACKET_VALID ((XCATALOG_PROP)56) 		/*!< @brief @generic Whether purchase packets are valid.
										  				@prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_MULTI_PART ((XCATALOG_PROP)57)	/*!< @brief @generic Whether the program is a multi-part IPPV event (aka a Formula1 event)
										  @prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_TEMP ((XCATALOG_PROP)58)			/*!< @brief @generic Whether the program is a temporary program, i.e. a program that is booked but
									 		 was not yet committed to the XTV PVR Services via a call to XCATALOG_FinishProcess().
										 	 @prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_MANUAL_RECORD ((XCATALOG_PROP)59)		/*!< @brief @generic Whether the program is a manual recording program.
										 		 @prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY ((XCATALOG_PROP)60)/*!< @brief @generic The frequency for when to set the next manual record showing.
													(See #E_XRECORD_MAN_FREQUENCY enumeration.)
										 			 @prop_type numeric, size: #XUSHORT */
#define 	E_XCATALOG_PROP_REVIEW_BUFFER ((XCATALOG_PROP)61)	 	/*!< @brief @generic Whether the program is a review buffer program.
										 		 @prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_SAVE_FROM_RB ((XCATALOG_PROP)62)	 	/*!< @brief @generic Whether program is a review buffer program which is set for saving.
										 	 @prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE ((XCATALOG_PROP)64) /*!< @brief @generic Whether the program has information coming from the schedule data
											  		see @ref info_acquisition for details.
										 			 @prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_SERVICE_INFO_AVAILABLE ((XCATALOG_PROP)65) /*!< @brief @generic Whether service information for the event is available already,
											 	relevant for child events only.
										 			 @prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_ADDED_AS_LINKED ((XCATALOG_PROP)66)	/*!< @brief @generic Whether the program was added by the EIT link mechanism.
										  		@prop_type numeric, size: #XUCHAR */
#define 	E_XCATALOG_PROP_LINK_ID ((XCATALOG_PROP)67)				/*!< @brief @generic The ID of the program linked to this program by the EIT link mechanism.
										  			@prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_REASON_TEXT ((XCATALOG_PROP)68)         /*!< @brief @generic The text containing the information regarding other programs that caused this
										   		program to be failed or partially recorded due to a tuner clash.
										  		@prop_type string, max size = #XCATALOG_REASON_TEXT_MAX_LEN */
#define 	E_XCATALOG_PROP_STRATEGY_SERIES ((XCATALOG_PROP)69)	/*!< @brief  @generic Whether the event is set for linking (using the series mechanism).
										  		@prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_PARENTAL_LOCK ((XCATALOG_PROP)70)		/*!< @brief @SKY Whether the event is subject to the parental lock mechanism.
										  		@prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_RADIO_SERVICE ((XCATALOG_PROP)71)		/*!< @brief @SKY Whether the event is on a radio channel, currently this property is managed by the application
										  		and only applicable for Manual Recordings.
										  		@prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_HISTORY_STATE ((XCATALOG_PROP)72)		/*!< @brief @generic History state of the program (see #XHISTORY_STATE enum)
										  			@prop_type numeric, size: #XULONG*/
#define 	E_XCATALOG_PROP_STREAM_ENCODING_TYPE ((XCATALOG_PROP)73) /*!< @brief @generic The encoding of the program's primary stream, one of the
										   #XSTREAM_ENCODING_TYPE values.
										  	@prop_type numeric, size: #XUCHAR */
#define     E_XCATALOG_PROP_STREAM_DEFINITION_TYPE ((XCATALOG_PROP)74)  /*!< @brief @generic The definition of the program's primary stream, one of the
											  		#XSTREAM_DEFINITION_TYPE values.
										  			@prop_type numeric, size: #XUCHAR */
#define 	E_XCATALOG_PROP_EVENT_NAME_EXTENDED ((XCATALOG_PROP)75)	/*!< @brief @HOT The event name in multiple languages. See @ref multi_lang_epg
										  			@prop_type #XDATA, max size = #MW_MAX_EVENT_NAME*(#MW_MAX_LANGS_NUM-1) */
#define 	E_XCATALOG_PROP_CHANNEL_NAME_EXTENDED ((XCATALOG_PROP)76)	/*!< @brief @HOT The channel name in multiple languages. See @ref multi_lang_epg
										  			@prop_type #XDATA, max size = #MW_MAX_EVENT_NAME*(#MW_MAX_LANGS_NUM-1) */
#define 	E_XCATALOG_PROP_EXT_EVENT_DESCR_EXTENDED ((XCATALOG_PROP)77)	/*!< @brief @HOT The synopsis in multiple languages. See @ref multi_lang_epg
										  			@prop_type #XDATA, max size = #MW_MAX_EVENT_SYNOPSIS*(#MW_MAX_LANGS_NUM-1) */
#define 	E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME ((XCATALOG_PROP)81)  /*!< @brief @generic The visibility time for the play planner.
										 	 		@prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_UCRID ((XCATALOG_PROP)82)			/*!< @brief @generic The program's unique content identifier.
										  @prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_PLANNER_FLAGS ((XCATALOG_PROP)83)    /*!< @brief @generic Bitmask of the planner screens in which to show the program.
										  	@prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_SIGNUP_HANDLE_ID ((XCATALOG_PROP)84)    /*!< @brief @generic The program's unique and persistent signup handle ID.
										  		@prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_SIGNUP_HANDLE_ROW ((XCATALOG_PROP)85)    /*!< @brief @generic The program's signup handle row number, used for quicker access to the signup database.
										  		@prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_BOOKING_TYPE ((XCATALOG_PROP)86)    /*!< @brief @generic The booking type (bitmask of #F_XBOOKING_TYPE flags).
										  @prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_SCHEDULED_START_OFFSET ((XCATALOG_PROP)87)  /*!< @brief @generic The offset of the event scheduled start time within the recording file.
										  @prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_SCHEDULED_END_OFFSET ((XCATALOG_PROP)88)    /*!< @brief @generic The offset of the event scheduled  end time within the recording file.
										  @prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_IS_DELETED ((XCATALOG_PROP)89)           /*!< @brief  @generic Whether program has been set to be deleted from the catalog. Actual
                                                      deletion should occur after the program is not in use (e.g. when playback ends).
										  		@prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_IS_RECORD_LED_ON ((XCATALOG_PROP)90)         /*!< @brief  @generic Whether record led is to be turned on when recording the program.
										  		@prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_IS_ENABLE_GT_USE ((XCATALOG_PROP)91)        /*!< @brief  @generic Whether guard time settings should be applied for this program.
										  		@prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE ((XCATALOG_PROP)92) /*!< @brief  @generic If #E_XCATALOG_PROP_IS_ENABLE_GT_USE is off for this program, whether to work in automatic mode or not.
										  		@prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_EXPIRATION_POLICY ((XCATALOG_PROP)93)       /*!< @brief @generic Policies for calculating program expiration time.
										  @prop_type numeric, size: #XULONG */
#define     E_XCATALOG_PROP_XPUSH_BITS ((XCATALOG_PROP)94)              /*!< @brief @generic XPUSH related bits, content is to be determined by XPUSH.
										  @prop_type numeric, size: #XULONG */
#define     E_XCATALOG_PROP_PVOD_EXPIRATION_TIME ((XCATALOG_PROP)95)    /*!< @brief @generic pVOD expiration time (seconds in UTC).
										  @prop_type numeric, size: #XULONG */
#define     E_XCATALOG_PROP_MED ((XCATALOG_PROP)96)    /*!< @brief @generic CA Maximum Entitlement Date (must purchase before this date) (seconds in UTC).
										  @prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_LOCATOR_IP_PROGRAM ((XCATALOG_PROP)97)			/*!< @brief @generic The IP_PROGRAM locator
										(reference to the asset within the IPVOD server)
										@prop_type #XDATA, max size = sizeof(#XLOCATOR_IP_PROGRAM) */

#define 	E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET ((XCATALOG_PROP)98)		/*!< @brief @generic Whether the program is an IP_PROGRAM asset
										@prop_type #XBOOL */

#define 	E_XCATALOG_PROP_OVERRIDE_DELETION_DATE ((XCATALOG_PROP)99)   /* @generic Override deletion date - explicit date when the content should be deleted (ANSI time format)
												Currently implemented only for DirecTV project, for other project returns defual value
										  		@prop_type numeric, size: #XULONG */

#define 	E_XCATALOG_PROP_ACTION_ON_FINISH_PROCESS_FALSE ((XCATALOG_PROP)102) /*!< @brief @generic Whether an action has to be done on the event when finishing process false.
															will be removed as soon as we get another fix.
													@prop_type numeric, size: #XULONG */

#define     E_XCATALOG_PROP_GROUP_PROGRAM_ID ((XCATALOG_PROP)104)/*!< @brief @generic The #E_XCATALOG_PROP_PROGRAM_ID value of the event
										  which is the group root.
										@prop_type #XULONG*/

#define 	E_XCATALOG_PROP_BOOKING_TIME ((XCATALOG_PROP)105)/*!< @brief @generic Time of booking event into XCATALOG
										 which is the group root.
										@prop_type #XULONG*/
#define     E_XCATALOG_PROP_IPVOD_EXPIRY_DATE  ((XCATALOG_PROP)106) /*!< @brief @generic IPVOD expiry date of the event.
											@prop_type #XULONG*/

#define     E_XCATALOG_PROP_STRATEGY_PULL_VOD  ((XCATALOG_PROP)107)	/*!< @brief @generic Whether the event is set for view over IP.
						 												@prop_type #XBOOL*/

#define     E_XCATALOG_PROP_STRATEGY_CIMP  ((XCATALOG_PROP)108)	/*!< @brief @generic Whether the event is set for content import.
																	@prop_type #XBOOL*/

#define     E_XCATALOG_PROP_CONTENT_SRC_URL  ((XCATALOG_PROP)109)	/*!< @brief @generic URL of the program content source for downloaded items.
																	@prop_type string, max size = #XCATALOG_MAX_CONTENT_SRC_URL_LEN*/

#define     E_XCATALOG_PROP_RECORD_BOOKING_STATUS  ((XCATALOG_PROP)110)	/*!< @brief @generic Status of the recording from the user's point of view,
																				without considering content parts recording for RB only. (see #XRECORD_BOOKING_STATUS enum)
													@prop_type numeric, size: #XULONG */
#define     E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS  ((XCATALOG_PROP)111)	/*!< @brief @generic Status of the downloading item. (see #XDOWNLOAD_BOOKING_STATUS enum)
													@prop_type numeric, size: #XULONG */
#define     E_XCATALOG_PROP_REMINDER_BOOKING_STATUS  ((XCATALOG_PROP)112)	/*!< @brief @generic Status of the reminder item. (see #XREMINDER_BOOKING_STATUS enum)
													@prop_type numeric, size: #XULONG */
#define     E_XCATALOG_PROP_AUTOTUNE_BOOKING_STATUS  ((XCATALOG_PROP)113)	/*!< @brief @generic Status of the auto-tune item. (see #XAUTOTUNE_BOOKING_STATUS enum)
													@prop_type numeric, size: #XULONG */
#define     E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS  ((XCATALOG_PROP)114)	/*!< @brief @generic Status of the content, regardless of the way it reached the STB. (see #XCONTENT_STATUS enum)
													@prop_type numeric, size: #XULONG */
#define     E_XCATALOG_PROP_IS_FAILED  ((XCATALOG_PROP)115)	/*!< @brief @generic Whether content acquisition had failed.
						 												@prop_type #XBOOL*/

#define     E_XCATALOG_PROP_IS_PROGRESSIVE_VIEW_ALLOWED  ((XCATALOG_PROP)116)	/*!< @brief @generic Whether progressive view (view during download) of the content is allowed.
																							Relevant for download items only.
						 												@prop_type #XBOOL*/
#define 	E_XCATALOG_PROP_XTV_S_ASSET_ID ((XCATALOG_PROP)117)         /*!< @brief @generic The identification of the VOD asset in the XTV-Server.
										  		@prop_type #XDATA, max size = #XCATALOG_XTV_S_ASSET_ID_LEN */
#define 	E_XCATALOG_PROP_XTV_S_ASSET_ID_LENGTH ((XCATALOG_PROP)118)    /*!< @brief @generic The actual length of #E_XCATALOG_PROP_XTV_S_ASSET_ID.
													@prop_type numeric, size: #XULONG */
#define		E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB ((XCATALOG_PROP)119) /*!< @brief @generic The expected size of a program in KB.
													@prop_type numeric, size: #XULONG */

#define		E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES ((XCATALOG_PROP)120) /*!< @brief @generic Accurate size of a program content in BYTES.
													Relevant for download items only.
													@prop_type xi64, size: #XI64 */

#define		E_XCATALOG_PROP_IS_QUOTA_RESERVED ((XCATALOG_PROP)121) /*!< @brief @generic Whether amount of quota is reserved by RCM for that item.
													Relevant for download items only.
													@prop_type #XBOOL */

#define 	E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS  ((XCATALOG_PROP)122)
        	/*!< @brief @generic the completion status from the download point of view.
             @prop_type numeric, size: #XULONG */

#define 	E_XCATALOG_PROP_END_TIME   ((XCATALOG_PROP)123)
        	/*!< @brief @generic scheduled end time of program (seconds in UTC).
                                                     @prop_type numeric, size: #XULONG*/

#define 	E_XCATALOG_PROP_CIMP_DURATION   ((XCATALOG_PROP)124)
        	/*!< @brief @generic The total time spend downloading content for this item.
                             Does not include time to download and process metadata.
                                                     @prop_type numeric, size: #XULONG*/

#define 	E_XCATALOG_PROP_IS_DOWNLOAD_EVENT   ((XCATALOG_PROP)125)
        	/*!< @brief @generic The event is a download event,
                             i.e. received via content import.
             @prop_type #XBOOL */

#define 	E_XCATALOG_PROP_GP_CORRECTION ((XCATALOG_PROP)(126))  /*!< @brief @correction of grace_period. Currentlly used in MOR only
																	   @prop_type numeric, size: #XULONG*/

#define     E_XCATALOG_PROP_DISK_LABEL ((XCATALOG_PROP)127)	/*!< @brief @generic Unique disk label of program's file location (for external disks)
													@prop_type string, size: XCATALOG_DISK_LABEL_LEN */

#define	    E_XCATALOG_PROP_IS_FILE_AVAILABLE ((XCATALOG_PROP)128)	/*!< @brief @generic Whether the program's file is available or not (for external disks)
													@prop_type #XBOOL*/

#define	    E_XCATALOG_PROP_IS_FILE_ACCESSIBLE ((XCATALOG_PROP)129)	/*!< @brief @generic Whether the program's file is accessible or not (for Shrek)
													@prop_type #XBOOL*/

#define     E_XCATALOG_PROP_CLIENT_BOOKING_DELETED ((XCATALOG_PROP)130) /*!< @brief @generic Whether an event is no longer booked by a client i.e. is a RB event only
													@prop_type #XBOOL*/

#define     E_XCATALOG_PROP_RB_SIZE_COUNTED ((XCATALOG_PROP)131) /*!< @brief @generic Whether this event is part of the RB (for xquota counting)
													@prop_type #XBOOL*/
#define     E_XCATALOG_PROP_RECORD_START_GT_OFFSET ((XCATALOG_PROP)132) /*!< @brief @generic The offset from the start of the file where the start Guard Time occured
                                                    (The others GT props are defined internally in the ctlg.h)
													@prop_type #XULONG*/


#define     E_XCATALOG_PROP_FED	((XCATALOG_PROP)133) /*!< @brief @generic CA Final Expiration Date (end of all entitlements)
													@prop_type #XULONG*/ /* exposed in x37 for CQ483597*/

#define	E_XCATALOG_PROP_SAVE_FROM_RB_EXTENT	((XCATALOG_PROP)134)
#define     E_XCATALOG_PROP_RB_FAILED_EVENT ((XCATALOG_PROP)135) /*!< @brief @generic  failed event property*/

#define     E_XCATALOG_PROP_CONTENT_OECM_URL ((XCATALOG_PROP)136) 	/*!< @brief @generic URL of the OECM source for downloaded items.
																	@prop_type string, max size = #XCATALOG_MAX_CONTENT_OECM_URL_LEN*/

#define     E_XCATALOG_PROP_XPUSH_STATUS_NOTIFY_SIGNUP ((XCATALOG_PROP)137) 	/*!< @brief @generic URL of the OECM source for downloaded items.
																		@prop_type string, max size = #XCATALOG_MAX_CONTENT_OECM_URL_LEN*/
#define 	E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME ((XCATALOG_PROP)138)		/*!< @brief @generic time offset at the scheduled start time of program (milliseconds in UTC).
											  									@prop_type numeric, size: #XLONG */
#define     E_XCATALOG_PROP_IS_THUMBNAIL_EXISTS ((XCATALOG_PROP)139)			/* CHECKS WHETHER THE THUMBNAIL FOR THE PARTICULAR RECORD EXISTS OR NOT */


#define     E_XCATALOG_PROP_CATCHUP_BROADCAST_START_TIME ((XCATALOG_PROP)140)        /* Check the start time of the PDL*/

/*properties added for companion devices*/
#define     E_XCATALOG_PROP_IS_RECORDING_SHAREABLE ((XCATALOG_PROP)141)			/*!< @brief  @ User can explicitly set weather the recording can be shared with clients or not
																				@prop_type #XBOOL*/
#define E_XCATALOG_PROP_SERVICE_TYPE ((XCATALOG_PROP)142)/*!< @brief @generic type of service
																		@prop_type XULONG */



#define     E_XCATALOG_PROP_BOOKING_DEVICE ((XCATALOG_PROP)143) /*!< @brief @generic  BOOKING DEVICE */

#define 	E_XCATALOG_PROP_SYSTEM_SHAREABLE	((XCATALOG_PROP)144)/*!< @brief  @ All the recordings in the system is sharable with the clients. Old recordings in server should not be shared
										  		@prop_type #XBOOL*/
#define		E_XCATALOG_PROP_OFFER_ID ((XCATALOG_PROP)145)/*!< @brief  @ Each record is associated with offer id from head end about the offer
										  		@prop_type #XULONG*/

#define     E_XCATALOG_PROP_RECORD_REPLAY_DESC ((XCATALOG_PROP)146) /* brief  In one byte Reserved	2bits,available_as_npvr	1 bit,available_as_catchup	1 bit,xtv_replay_control 2bit,xtv_record_control 2bit
                                                                    @prop_type #XUCHAR*/


#define 	E_XCATALOG_PROP_CONTENT_ENCRYPTION_TYPE ((XCATALOG_PROP)147) /*!< @brief @generic The encryption type of the content stored ("CA" or "DRM" encryption type)
										   size: #XUCHAR */

#define 	E_XCATALOG_PROP_XDB_DP_SYNC ( (XCATALOG_PROP)148 ) /*only used for EMD projects.This is not added to xdb.used as only a mapping to DP */

#define 	E_XCATALOG_PROP_IP_EVT_TYPE   ( (XCATALOG_PROP)149 ) /* To distinguish between CA PDL AND ABR VOD, only used for EMD projects.This is not added to xdb.used as only a mapping to DP */

#define 	E_XCATALOG_PROP_AD_INPTS ( (XCATALOG_PROP)150 ) /*used for BDL , specific for ads ,inpoint value downloaded from mhc catalogue object*/
#define 	E_XCATALOG_PROP_AD_OUTPTS ( (XCATALOG_PROP)151 ) /*used for BDL , specific for ads,outoint value downloaded form mhc catalogue object */
#define 	E_XCATALOG_PROP_AD_DURATION ( (XCATALOG_PROP)152 ) /*used for BDL , specific for ads, duration downloaed from mhc catalogue object */

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE
#define XCATALOG_EXTERNAL_PROP_LAST E_XCATALOG_PROP_OFFER_ID+1

/*
NOTE: If you add a new filter or a new sort then update the below functions in properties_msdb.c file

CATALOG_PopulateFilterInformation()

CATALOG_PopulateSortFilterInformation()

GetFilterInfoIndexForFilter()

GetSortInfoIndexForSort()

*/

#endif

#define XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START 250  /*!< @brief begining of range for project specifc properties */



#define XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_END 449 /*!< @brief end of range for project specifc properties */

#define XCATALOG_PROP_TRANSCODE_RANGE_START		450
#define XCATALOG_PROP_TRANSCODE_RANGE_END		499
#define XCATALOG_PROP_INTERNAL_START 500 /*!< @brief start of range for internal properties */

/* Implementation note - actual number of properties in the DB is 256. However, many of the properties above are not real properties
 so the number of XCATALOG properties can be higher. */
#define XCATALOG_PROP_INTERNAL_END 1300 /*!< @brief end of range for internal properties */

#ifdef XTVSER_FEATURE_EMD_SUPPORT

#define XCATALOG_PROP_MSP_RANGE_START		(XCATALOG_PROP_INTERNAL_START + 1)
	/*!< @brief begining of range for MSP properties */

#define XCATALOG_PROP_MSP_RANGE_END			(XCATALOG_PROP_MSP_RANGE_START + 20)
	/*!< @brief end of range for MSP properties */

#define XCATALOG_PROP_IMPORT_RANGE_START	(XCATALOG_PROP_MSP_RANGE_END + 1)
	/*!< @brief begining of range for Import properties */

#define XCATALOG_PROP_IMPORT_RANGE_END		(XCATALOG_PROP_IMPORT_RANGE_START + 30)
	/*!< @brief end of range for Import properties */

#define XCATALOG_PROP_XTVSER_RANGE_START	(XCATALOG_PROP_IMPORT_RANGE_END + 1)
	/*!< @brief begining of range for XTV services properties */

#define XCATALOG_PROP_XTVSER_RANGE_END		(XCATALOG_PROP_XTVSER_RANGE_START + 100)
	/*!< @brief end of range for XTV services properties */

#define XCATALOG_PROP_CTLG_RANGE_START		(XCATALOG_PROP_XTVSER_RANGE_END + 1)
	/*!< @brief begining of range for Catalog module internal properties */

#define XCATALOG_PROP_CTLG_RANGE_END		(XCATALOG_PROP_CTLG_RANGE_START + 20)
	/*!< @brief end of range for Catalog module internal properties */

typedef enum _E_XCATALOG_PROP_XCATALOG_INTERNAL
{
	E_XCATALOG_PROP_VALID_FROM_VERSION_NUMBER=XCATALOG_PROP_CTLG_RANGE_START,	/*	indicates from which XTV version																		this entry shall be recognized. if entry is not recognize in current version, it will be deleted by XCATALOG during clean up processe | XULONG |	*/

	E_XCATALOG_PROP_IS_GROUP_HEADER, /*!< \general Is this program represents a group.
								   i.e. are there other Catalog programs that have E_XCATALOG_PROP_GROUP_PROGRAM_ID
								   which equals E_XCATALOG_PROP_PROGRAM_ID of this entry.
													\prop_type  XBOOL */

	//TBD - put those properties on Sky specific section
	E_XCATALOG_PROP_IPVOD_CATALOGUE_ID,		/*!< \SKY Supplied STB catalogue identifier.
													\prop_type numeric, size: #XUSHORT*/

	E_XCATALOG_PROP_IPVOD_PROGRAMME_ID,		/*!< \SKY Asset programme identifier on VCS.
													\prop_type numeric, size: #XULONG */

	E_XCATALOG_PROP_IPVOD_GROUP_PROGRAMME_ID,	/*!< \SKY Group programme identifier that the asset is a member of.
													\prop_type numeric, size: #XULONG */


	E_XCATALOG_PROP_COLLAPSE_HIDDEN, /*!< @brief @SKY Collapse type of event on Planner screen.
											Calculated according E_XFILTER_HIDDEN.
										   values are define in #E_COLLAPSE_CATEGORY.
										  @prop_type numeric, size: #XUCHAR */

	E_XCATALOG_PROP_COLLAPSE_VIEWED, /*!< @brief @SKY Collapse type of event on Viewed screen.
										   values are define in #E_COLLAPSE_CATEGORY.
											Calculated according E_XFILTER_VIEWED.
										  @prop_type numeric, size: #XUCHAR */

	E_XCATALOG_PROP_COLLAPSE_RECORDED, /*!< @brief @SKY Collapse type of event on Recorded screen.
										   values are define in #E_COLLAPSE_CATEGORY.
											Calculated according E_XFILTER_RECORDED.
										  @prop_type numeric, size: #XUCHAR */

	E_XCATALOG_PROP_COLLAPSE_ON_DEMAND, /*!< @brief @SKY Collapse type of event on Push VOD screen.
										   values are defined in #E_COLLAPSE_CATEGORY.
										   Calculated acording E_XFILTER_ON_DEMAND.
										  @prop_type numeric, size: #XUCHAR */

	E_XCATALOG_PROP_COLLAPSE_ON_DEMAND_BOX_OFFICE, /*!< @brief @SKY Collapse type of event on Box Office screen.
										   values are defined in #E_COLLAPSE_CATEGORY.
										   Calculated according to E_XFILTER_ON_DEMAND_BOX_OFFICE.
										  @prop_type numeric, size: #XUCHAR */
	E_XCATALOG_PROP_SEARCH_BY_PARAMS, /*!< @brief @SKY Collapse type of event on Search screen.
										   values are defined in #E_COLLAPSE_CATEGORY.
										   Calculated acording E_XFILTER_SEARCH_BY_PARAMS.
										  @prop_type numeric, size: #XUCHAR */

	E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER_HIDDEN, /*!< @brief @SKY Whether a header had a member which is RECORDING
															on Planner screen.
															Calculated acording E_XFILTER_ON_DEMAND.
															@prop_type #XBOOL */
	E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER_RECORDED, /*!< @brief @SKY Whether a header had a member which is RECORDING
															on Recorded screen.
															Calculated acording E_XFILTER_RECORDED.
															@prop_type #XBOOL */

    E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER_VIEWED, /*!< @brief @SKY Whether a header had a member which is RECORDING
															on Viewed screen.
															Calculated acording E_XFILTER_VIEWED.
															@prop_type #XBOOL */

	E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER_SEARCH_BY_PARAMS, /*!< @brief @SKY Whether a header had a member which is RECORDING
															on Search screen.
															Calculated acording E_XFILTER_SEARCH_BY_PARAMS.
															@prop_type #XBOOL */


	/* Reserved properties - used only for backward compatability - defined internally, can change order*/
	E_XCATALOG_PROP_RESERVED_1,
	E_XCATALOG_PROP_RESERVED_2,
	E_XCATALOG_PROP_RESERVED_3,
	E_XCATALOG_PROP_RESERVED_4,

	/* end */
	E_XCATALOG_PROP_XCATALOG_INTERNAL_LAST				/*  Last element in XCATALOG internal properties */

}E_XCATALOG_PROP_XCATALOG_INTERNAL;
#endif
/* @} */


/** @addtogroup x37_catalog_data_operations  */
/* @{ */

/*****************************************************************************/
/* various catalog properties sizes */

#define XCATALOG_PRICE_STRING_GET_UNICODE_MAX_LEN (25)

#define XCATALOG_PRICE_STRING_MAX_LEN (12) /* Pay per View price strings length */


#define XFILE_NAME_MAX_LEN      (9) /*!< @brief catalog file name length */
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
#define XFILE_FULL_PATH_NAME_MAX_LEN	(128)
#elif defined (XTVSER_FEATURE_USE_TMPFS)
#define XFILE_FULL_PATH_NAME_MAX_LEN	(32)
#else
#define XFILE_FULL_PATH_NAME_MAX_LEN	(12)	/*!< @brief catalog full path file name length */
#endif

#define XCA_SERV_DATA_MAX_LEN       (16) /*!< @brief max length for #E_XCATALOG_PROP_CA_SERV_DATA property */

#define XCATALOG_REASON_TEXT_MAX_LEN    ((MW_MAX_EVENT_NAME * 2)+2)   /*!< @brief max length for #E_XCATALOG_PROP_REASON_TEXT property */

#define  XCATALOG_COPY_INDEX_DEFAULT (0) /*!< @brief default value for the #E_XCATALOG_PROP_COPY_INDEX property */

#define XCATALOG_EXP_DATE_DEFAULT 	(0) /*!< @brief the default expiry date = 0 = never expires */

#define XCATALOG_PLANNER_VISIBILITY_TIME_DEFAULT        (0)			/*!< @brief default visibility time, for property #E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME */

#define XCATALOG_PLANNER_VISIBILITY_TIME_MAX           (0xFFFFFFF)	/*!< @brief event is never visible in the play planner screens (In DTV only applies for #F_XBOOKING_TYPE_PUSH events), relevant for property #E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME */

#define XCATALOG_MAX_CONTENT_SRC_URL_LEN  (512) /*!< @brief max length of #E_XCATALOG_PROP_CONTENT_SRC_URL property. */

#define XCATALOG_MAX_CONTENT_OECM_URL_LEN  (512) /*!< @brief max length of #E_XCATALOG_PROP_CONTENT_SRC_URL property. */

#define XCATALOG_XTV_S_ASSET_ID_LEN (256)  /*!< @brief Length of #E_XCATALOG_PROP_XTV_S_ASSET_ID property. */

#define XCATALOG_DISK_LABEL_LEN (13)    /*!< @brief Length of E_XCATALOG_PROP_DISK_LABEL property (8.3 format + 1 for NULL terminator) */

#define XCATALOG_DISK_ID_LEN (18)       /*!< @brief Length of the Disk ID stored in
                                            [STB_ID].[Format_Timestamp] in "%08x.%08x" format. Example - disk unique ID will be
                                            "000FFFFF.00AAAAAA" for STB ID = 0xFFFFF and Format_Timestamp=0xAAAAAA.*/

#if (XCATALOG_DISK_LABEL_LEN != XTV_DISK_LABEL_LENGTH)
#error "Disk label len is not synchronize between the catalog and xtvtypes"
#endif


#define XCATALOG_CONTENT_ID_MAX_LEN 128

#ifdef MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN
	#if MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN > XCATALOG_CONTENT_ID_MAX_LEN
		#error "update XCATALOG_CONTENT_ID_MAX_LEN according to sizeof MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN \
			and increment schema number"
	#endif
#endif


/*****************************************************************************/
/** @brief Values describing the status of an event that was scheduled for a recording and/or a reminder.
 They are used for the #E_XCATALOG_PROP_EVENT_STATUS property.
 Replaced by various enums - #XRECORD_BOOKING_STATUS, #XREMINDER_BOOKING_STATUS, #XAUTOTUNE_BOOKING_STATUS, #XCONTENT_STATUS
			and  #E_XCATALOG_PROP_IS_FAILED property. */
typedef enum XEVENT_STATUS_ {
    E_XEVENT_STAT_ILLEGAL           = 0,    /*!< @brief No available status*/
    E_XEVENT_STAT_RESERVED_1        = 1,    /* reserved value */
    E_XEVENT_STAT_RECORD            = 2,    /*!< @brief  The program is scheduled to be recorded. */
    E_XEVENT_STAT_RESERVED_2        = 3,    /* reserved value */
    E_XEVENT_STAT_RECORDING         = 4,    /*!< @brief The program is currently being recorded.*/
    E_XEVENT_STAT_PARTIAL_RECORDING = 5,    /*!< @brief The program is currently in the process of partially recording.*/
    E_XEVENT_STAT_FAILED_RECORDING  = 6,    /*!< @brief The program failed to be recorded. */
    E_XEVENT_STAT_RECORDED          = 7,    /*!< @brief The program was recorded.*/
    E_XEVENT_STAT_PARTIAL_RECORDED  = 8,    /*!< @brief The program was partially recorded.*/
    E_XEVENT_STAT_REMIND             = 9,   /*!< @brief The program is scheduled for a reminder.*/
    E_XEVENT_STAT_REMINDED           = 10,   /*!< @brief A reminder was sent to the application for this program.*/
    E_XEVENT_STAT_RESERVED_3	     = 11,   /* Reserved value */
    E_XEVENT_STAT_RESERVED_4         = 12,   /* Reserved value */
	E_XEVENT_REMIND_STAT_FAILED        = 13,  /*!< @brief Reminder failed for the program (currently used only in PSCLite). */
	E_XEVENT_AUTOTUNE_STAT_TO_AUTOTUNE = 14,  /*!< @brief Program is booked for auto-tune (currently used only in PSCLite). */
	E_XEVENT_AUTOTUNE_STAT_REMINDED 	 = 15,	/*!< @brief Auto-tune program for which the reminder was sent (currently used only in PSCLite). */
	E_XEVENT_AUTOTUNE_STAT_AUTOTUNED	 = 16,	/*!< @brief Program successfully autotuned (currently used only in PSCLite). */
	E_XEVENT_AUTOTUNE_STAT_FAILED 		 = 17,	/*!< @brief Auto-tune to the program failed (currently used only in PSCLite). */
    E_XEVENT_STAT_SUSPENDED_RECORDING  = 18,    /*!< @brief Program recording had been interrupted, content is temporarily unavailable.*/
    E_XEVENT_STAT_FAILED_RECORDING_CORRUPTED  = 19,    /*!< @brief Program failed to be recorded, content is corrupted and recording cannot be restarted.*/
	E_XEVENT_STAT_LAST	 /* dummy - last enum value */
#ifdef ENABLE_LP64_SUPPORT
   ,E_XEVENT_STAT_64BIT_LAST = 0xFFFFFFFFFFFFFFFFUL
#endif /* ENABLE_LP64_SUPPORT */
} XEVENT_STATUS;

/** @brief Values describing the status of the recording request. They are used for the #E_XCATALOG_PROP_RECORD_BOOKING_STATUS property. */
typedef enum XRECORD_BOOKING_STATUS_ {
    E_XRECORD_BOOKING_STATUS_ILLEGAL           = 0,    /*!< @brief No available status*/
    E_XRECORD_BOOKING_STATUS_TO_RECORD         = 1,    /*!< @brief Event booked for recording*/
    E_XRECORD_BOOKING_STATUS_STARTING_RECORD   = 2,    /*!< @brief Event is starting record process*/
    E_XRECORD_BOOKING_STATUS_RECORDING         = 3,    /*!< @brief Event is currently recording */
    E_XRECORD_BOOKING_STATUS_ENDING_RECORD     = 4,    /*!< @brief Event is ending recording process*/
    E_XRECORD_BOOKING_STATUS_ENDED             = 5,    /*!< @brief Event recording has ended */
    E_XRECORD_BOOKING_STATUS_SUSPENDED         = 6,    /*!< @brief Event recording is temporarily suspended */
    E_XRECORD_BOOKING_STATUS_LAST               	   /*!< @brief Dummy last value */
#ifdef ENABLE_LP64_SUPPORT
   ,E_XRECORD_BOOKING_STATUS_64BIT_LAST = 0xFFFFFFFFFFFFFFFFUL
#endif /* ENABLE_LP64_SUPPORT */
} XRECORD_BOOKING_STATUS;

/** @brief Values describing the status of the downloading request. They are used for the #E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS property. */
typedef enum XDOWNLOAD_BOOKING_STATUS_ {
    E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL              = 0,    /*!< @brief No available status*/
    E_XDOWNLOAD_BOOKING_STATUS_TO_DOWNLOAD 			= 1,    /*!< @brief Event booked for download */
    E_XDOWNLOAD_BOOKING_STATUS_STARTING_DOWNLOAD 	= 2,    /*!< @brief Event is starting download process*/
    E_XDOWNLOAD_BOOKING_STATUS_DOWNLOADING        	= 3,    /*!< @brief Event is currently downloading */
    E_XDOWNLOAD_BOOKING_STATUS_ENDING_DOWNLOAD 		= 4,    /*!< @brief Event is ending downloading process*/
    E_XDOWNLOAD_BOOKING_STATUS_ENDED           		= 5,    /*!< @brief Event downloading has ended */
    E_XDOWNLOAD_BOOKING_STATUS_SUSPENDED           	= 6,    /*!< @brief Event downloading is temporarily suspended */
    E_XDOWNLOAD_BOOKING_STATUS_LAST               			/*!< @brief Dummy last value */
#ifdef ENABLE_LP64_SUPPORT
    ,E_XDOWNLOAD_BOOKING_STATUS_64BIT_LAST = 0xFFFFFFFFFFFFFFFFUL
#endif /* ENABLE_LP64_SUPPORT */
} XDOWNLOAD_BOOKING_STATUS;

/** @brief Values describing the status of the reminder request. They are used for the #E_XCATALOG_PROP_REMINDER_BOOKING_STATUS property. */
typedef enum XREMINDER_BOOKING_STATUS_ {
    E_XREMINDER_BOOKING_STATUS_ILLEGAL           = 0,    /*!< @brief No available status*/
    E_XREMINDER_BOOKING_STATUS_TO_REMIND         = 1,    /*!< @brief Event booked for reminder*/
    E_XREMINDER_BOOKING_STATUS_REMINDED          = 2,    /*!< @brief Event had been reminded */
    E_XREMINDER_BOOKING_STATUS_LAST               		 /*!< @brief Dummy last value */
#ifdef ENABLE_LP64_SUPPORT
    ,E_XREMINDER_BOOKING_STATUS_64BIT_LAST = 0xFFFFFFFFFFFFFFFFUL
#endif /* ENABLE_LP64_SUPPORT */
} XREMINDER_BOOKING_STATUS;

/** @brief Values describing the status of the auto-tuning request. They are used for the #E_XCATALOG_PROP_AUTOTUNE_BOOKING_STATUS property. */
typedef enum XAUTOTUNE_BOOKING_STATUS_ {
    E_XAUTOTUNE_BOOKING_STATUS_ILLEGAL           = 0,    /*!< @brief No available status*/
    E_XAUTOTUNE_BOOKING_STATUS_TO_AUTOTUNE       = 1,    /*!< @brief Event booked for auto-tune*/
    E_XAUTOTUNE_BOOKING_STATUS_AUTOTUNED         = 2,    /*!< @brief Event had been auto-tuned */
    E_XAUTOTUNE_BOOKING_STATUS_LAST              		 /*!< @brief Dummy last value */
} XAUTOTUNE_BOOKING_STATUS;

/** @brief Values describing the status of the content acquisition. They are used for the #E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS property. */
typedef enum XCONTENT_STATUS_ {
    E_XCONTENT_STATUS_ILLEGAL       = 0,    /*!< @brief No available status*/
    E_XCONTENT_STATUS_NO_CONTENT 	= 1,    /*!< @brief No content available*/
    E_XCONTENT_STATUS_PARTIAL 		= 2,    /*!< @brief Only part of the content is available */
    E_XCONTENT_STATUS_ALL          	= 3,    /*!< @brief All content so far is available */
    E_XCONTENT_STATUS_CORRUPTED     = 4,    /*!< @brief Content is corrupted and cannot be accessed */
    E_XCONTENT_STATUS_LAST               	/*!< @brief Dummy last value */
#ifdef ENABLE_LP64_SUPPORT
    ,E_XCONTENT_STATUS_64BIT_LAST = 0xFFFFFFFFFFFFFFFFUL
#endif /* ENABLE_LP64_SUPPORT */
} XCONTENT_STATUS;


/** @brief Values describing the completion status from the download point of view . They are used for the E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS  property. */
typedef enum XDOWNLOAD_COMPLETION_STATUS_ {
    E_XDOWNLOAD_COMPLETION_UNDEF                  = 0,    /*!< @brief No available status */
    E_XDOWNLOAD_COMPLETION_NORMAL                 = 1,    /*!< @brief Normal termination                                                                           */
    E_XDOWNLOAD_COMPLETION_TERM_APPLICATION       = 2,    /*!< @brief Import terminated completion by application                                                  */
    E_XDOWNLOAD_COMPLETION_TERM_SHUTDOWN          = 3,    /*!< @brief Import terminated because the system was shutdown                                            */
    E_XDOWNLOAD_COMPLETION_TERM_PFR               = 4,    /*!< @brief Import terminated because the system was shutdown and power failure recovery did not succeed */
    E_XDOWNLOAD_COMPLETION_TERM_DISK_CONFLICT     = 5,    /*!< @brief Import terminated because of a disk conflict                                                 */
    E_XDOWNLOAD_COMPLETION_TERM_IP_CONFLICT       = 6,    /*!< @brief Import terminated because no IP resource was allocated                                       */
    E_XDOWNLOAD_COMPLETION_LAST                           /*!< @brief Dummy last value  */
} XDOWNLOAD_COMPLETION_STATUS;


typedef enum XTRANSCODE_BOOKING_STATUS_ {
    E_XTRANSCODE_BOOKING_STATUS_ILLEGAL              = 0,    /*!< @brief No available status*/
    E_XTRANSCODE_BOOKING_STATUS_TO_TRANSCODE                                 = 1,    /*!< @brief Event booked for transcode */
    E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE = 2,    /*!< @brief Event is starting transcode process*/
    E_XTRANSCODE_BOOKING_STATUS_TRANSCODING                     = 3,    /*!< @brief Event is currently transcoding */
    E_XTRANSCODE_BOOKING_STATUS_ENDING_TRANSCODE                        = 4,    /*!< @brief Event is ending transcode process*/
    E_XTRANSCODE_BOOKING_STATUS_ENDED                                   = 5,    /*!< @brief Event transcode has ended */
    E_XTRANSCODE_BOOKING_STATUS_SUSPENDED                          = 6,    /*!< @brief Event transcode is temporarily suspended */
    E_XTRANSCODE_BOOKING_STATUS_LAST                                                       /*!< @brief Dummy last value */
#ifdef ENABLE_LP64_SUPPORT
   ,E_XTRANSCODE_BOOKING_STATUS_64BIT_LAST = 0xFFFFFFFFFFFFFFFFUL
#endif /* ENABLE_LP64_SUPPORT */

} XTRANSCODE_BOOKING_STATUS;

typedef enum _XPURCHASED_OFFER_TYPE_ {
    E_XPURCHASED_OFFER_TYPE_UNDEF = 0,       /*!< @brief Undefined type*/
    E_XPURCHASED_OFFER_TYPE_BUYTOOWN = 1,    /*!< @brief Buy To Own*/
    E_XPURCHASED_OFFER_TYPE_TVOD_GROUP = 2,  /*!< @brief TVOD Rental Group*/
    E_XPURCHASED_OFFER_TYPE_ISU = 3,         /*!< @brief Impulse subscription upgrade*/
    E_XPURCHASED_OFFER_TYPE_LAST
}XPURCHASED_OFFER_TYPE;

/*****************************************************************************/
/* These values describe the possible planner visibility types for #E_XCATALOG_PROP_PLANNER_FLAGS property*/
#define F_XPLANNER_FLAGS_UNDEF (0x00)     /*!< @brief Undefined value for planner flags */

#define F_XPLANNER_FLAGS_SHOWINGS (0x01)     /*!< @brief Show in "Play Showings" */
#define F_XPLANNER_FLAGS_DVR_SERVICES  (0x02)  /*!< @brief Show in "Play DVR Services" */
#define F_XPLANNER_FLAGS_SCHEDULER_PURCHASES	(0x04)  /*!< @brief Show in "Purchases" */
#define F_XPLANNER_FLAGS_SCHEDULE_HISTORY		(0x08)  /*!< @brief Show in "History" */

#define F_XPLANNER_FLAGS_PLANNER	(0x10)  /*!< @brief Show in planner */
#define F_XPLANNER_FLAGS_ON_DEMAND_PLANNER	(0x20)  /*!< @brief Show in pVOD screens */
#define F_XPLANNER_FLAGS_CSER	(0x40)  /*!< @brief Show in CSER screens */

#define F_XPLANNER_FLAGS_USER		F_XPLANNER_FLAGS_SHOWINGS
#define F_XPLANNER_FLAGS_NETWORK	F_XPLANNER_FLAGS_DVR_SERVICES

/*****************************************************************************/
/* These values maps the bits in the #E_XCATALOG_PROP_EXPIRATION_POLICY bitmask property*/
#define F_XEXPIRATION_POLICY_IPPV			(0x01)  /*!< @brief Use IPPV expiration information */
#define F_XEXPIRATION_POLICY_PVOD			(0x02)  /*!< @brief Use pVOD expiration information */
#define F_XEXPIRATION_POLICY_PULL_VOD		(0x04)  /*!< @brief Use PullVOD expiration information */
#define F_XEXPIRATION_POLICY_HEADEND_PVOD   (0x08)  /*!< @brief Use headend PVOD expiration information */

/*****************************************************************************/
/** @brief These values describe the possible booking types for #E_XCATALOG_PROP_BOOKING_TYPE property*/
typedef enum F_XBOOKING_TYPE_ {
    F_XBOOKING_TYPE_UNDEF = 0x00,   /*!< @brief Undefined booking type. */

    F_XBOOKING_TYPE_EXPLICIT = 0x01,  /*!< @brief Booking was performed explicitly by the viewer. */
    F_XBOOKING_TYPE_RECURRING = 0x02, /*!< @brief Whether the booking is recurring or single. */
    F_XBOOKING_TYPE_PUSH = 0x04,      /*!< @brief Content is pushed. */
    F_XBOOKING_TYPE_PULL = 0x08,      /*!< @brief Content is pulled. */
    F_XBOOKING_TYPE_REMBOOK = 0x80,   /*!< @brief Content is rembook. */
    F_XBOOKING_TYPE_SERIES = 0x100,   /*!< @brief Content is part of a series. */
    F_XBOOKING_TYPE_FIND = 0x200,     /*!< @brief Content is "find" (i.e. part of a search). */
    F_XBOOKING_TYPE_OPTIONAL = 0x400, /*!< @brief Content is an "optional" software download event (applies to DIRECTV only).*/
    F_XBOOKING_TYPE_PROMO = 0x800,   /*!< @brief  Content is pushed promo */
    F_XBOOKING_TYPE_XADS = 0x1000,      /*!< @brief Content is an Ad. */
    F_XBOOKING_TYPE_TRANSCODE = 0x2000,
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    F_XBOOKING_TYPE_CSER=0x4000,
#endif
#ifdef XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
    F_XBOOKING_TYPE_REMBOOK_OPERATOR_INITIATED = 0x8000,   /*!< @brief Content is operator initiated remote booking. */
#endif //XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
    F_XBOOKING_TYPE_LAST     /* dummy - last enum value */
#ifdef ENABLE_LP64_SUPPORT
    ,F_XBOOKING_TYPE_64BIT_LAST = 0xFFFFFFFFFFFFFFFFUL
#endif /* ENABLE_LP64_SUPPORT */
} F_XBOOKING_TYPE;

/* @brief Partial Chunk Policy value to be used for BDL events */
typedef enum F_XPARTIAL_CHUNK_POLICY_ {
	F_XPARTIAL_CHUNK_POLICY_FULL = 0x00,          /* FULL:The STB shall consider the chunk acquired only when all packets are acquired */
	F_XPARTIAL_CHUNK_POLICY_CONFIGURABLE = 0x01, /* CONFIGURABLE: then the STB will use a configurable value to determine the threshold, in number of packets,
              									for deciding whether the chunk is considered as recorded or not */
	F_XPARTIAL_CHUNK_POLICY_ANY  = 0x02
}F_XPARTIAL_CHUNK_POLICY ;

/* @} */


/** @addtogroup x37_catalog_prog_operations  */
/* @{ */

/*****************************************************************************/
/** @brief The event booking strategy values used when booking a new program to XTV Services */

typedef enum F_XBOOKING_STRATEGY_ {
	F_XBOOKING_STRATEGY_NONE = 0x00,

    F_XBOOKING_STRATEGY_RECORD = 0x01, /*!< @brief Book the event for recording. */
    F_XBOOKING_STRATEGY_SOFTWARE_DOWNLOAD = 0x02, /*!< @brief Book the event as a software download event. */
	F_XBOOKING_STRATEGY_BACKGROUND_REC = 0x04, /*!< @brief Book event for recording as a background recording */
	F_XBOOKING_STRATEGY_RESERVED_1 = 0x08,

	F_XBOOKING_STRATEGY_RESERVED_2 = 0x10,
	F_XBOOKING_STRATEGY_RESERVED_3 = 0x20,
	F_XBOOKING_STRATEGY_FOREGROUND_REC = 0x40, /*!< @brief Book event for recording as a foreground recording */
    F_XBOOKING_STRATEGY_REMIND = 0x80, /*!< @brief Book the event for a reminder. */

	F_XBOOKING_STRATEGY_AUTOTUNE = 0x0100, /*!< @brief Book event for auto-tune (currently supported only in PSCLite)*/

	F_XBOOKING_STRATEGY_PULL_VOD = 0x1000, /*!< @brief Book event for view over IP */
	F_XBOOKING_STRATEGY_CIMP = 0x2000 /*!< @brief Book event for content import*/
} F_XBOOKING_STRATEGY;

#ifdef XTVSER_CONFIG_OBSOLETE_BOOKING_STRATEGY
typedef XUCHAR      XBOOKING_STRATEGY; /*!< @brief Bit mask of the #F_XBOOKING_STRATEGY values */
#else /* XTVSER_CONFIG_OBSOLETE_BOOKING_STRATEGY */
typedef XULONG      XBOOKING_STRATEGY; /*!< @brief Bit mask of the #F_XBOOKING_STRATEGY values */
#endif /* XTVSER_CONFIG_OBSOLETE_BOOKING_STRATEGY.. #else */


/** @brief version of the ip_program booking parameters structure */
typedef enum XIP_PROGRAM_BOOKING_PARAMS_TYPE_ {
	E_XIP_PROGRAM_BOOKING_PARAMS_TYPE_UNDEF = 0,
	E_XIP_PROGRAM_BOOKING_PARAMS_TYPE_VERSION1,    /*!< @brief The initial structure */
	E_XIP_PROGRAM_BOOKING_PARAMS_TYPE_LAST
} XIP_PROGRAM_BOOKING_PARAMS_TYPE;

/** @brief The IP_PROGRAM assets booking parameters (used when booking a new asset to XTV Services)*/
typedef struct XIP_PROGRAM_BOOKING_PARAMS_
{
#ifdef XTVSER_CONFIG_37_PRE_PDL_COMPATIBILITY
	XULONG place_holder;   /*!< @brief place holder */
#endif  /* XTVSER_CONFIG_37_PRE_PDL_COMPATIBILITY */
	XIP_PROGRAM_BOOKING_PARAMS_TYPE version; /*!< @brief The version of the structure definition used by the client. */
	XBOOKING_STRATEGY strategy; /*!< @brief The strategy for which this item is booked. */

} XIP_PROGRAM_BOOKING_PARAMS;

/* @} */

/** @addtogroup x37_catalog_prog_operations  */
/* @{ */

/** @brief Confirm deletion value before actually deleting the event*/
typedef enum _XCATALOG_CONFIRM_DELETION_STATUS
{
    E_XCATALOG_CONFIRM_DELETION_STATUS_ILLEGAL  = 0,	/*!< @brief  An illegal value */
	E_XCATALOG_CONFIRM_DELETION_STATUS_ALLOW,			/*!< @brief Allow immediate item deletion */
	E_XCATALOG_CONFIRM_DELETION_STATUS_DONT_CARE,		/*!< @brief Don't care about that item (same affect as E_XCATALOG_CONFIRM_DELETION_STATUS_ALLOW) */
    E_XCATALOG_CONFIRM_DELETION_STATUS_WAIT,			/*!< @brief Do not delete, wait for XCATALOG_ContinueDeletion */
	E_XCATALOG_CONFIRM_DELETION_STATUS_LAST
} XCATALOG_CONFIRM_DELETION_STATUS;

typedef XCATALOG_CONFIRM_DELETION_STATUS (*XCATALOG_CONFIRM_DELETION_FUNCTION) (_in_ XPROGRAM_ID id); /*!< @brief Callback function set by client who needs to approve that deletion is allowed before actual deletion occurs */

/* @} */
typedef enum _XSERVICE_TYPE
{
	E_XSERVICE_ALL_TYPES 				,
	E_XSERVICE_DIGITAL_TV 				,   				/* 1 - Digital TV         */
	E_XSERVICE_DIGITAL_RADIO 			,         			/* 2 - Digital Radio             */
	E_XSERVICE_TELETEXT 				,					/* 3 - Teletext                  */
	E_XSERVICE_NVOD_REFERENCE 			,					/* 4 - NVOD reference service    */
	E_XSERVICE_NVOD_TIME_SHIFT 			,					/* 5 - NVOD time-shifted service */
	E_XSERVICE_MOSAIC 					,           		/* 6 - Mosiac service            */
	E_XSERVICE_PAL_CODED 				,  					/* 7 - PAL coded service         */
	E_XSERVICE_SECAM_CODED 				,					/* 8 - SECAM coded service       */
	E_XSERVICE_D_D2_MAC_CODED 			,           		/* 9 - D/D2-MAC                  */
	E_XSERVICE_FM_RADIO 				,           		/* 10 - FM radio                 */
	E_XSERVICE_NTSC_CODED 				,					/* 11 - NTSC coded service       */
	E_XSERVICE_DATA_BROADCAST 			,					/* 12 - Data broadcast service   */
	/* 0x0D reserved Common Interface use */
	E_XSERVICE_RCS_MAP 					= (0x0E),			/* 14 - RCS map                  */
	E_XSERVICE_RCS_FLS 					,					/* 15 - RCS FLS                  */
	E_XSERVICE_DVB_MHP					,           		/* 16 - DVB MHP service          */

	E_XSERVICE_MPEG2_HD_DIGITAL_TV	 	,           		/*17 - MPEG2 HD Digital  Tv  */

	/* 0x12 to 0x15 reserved for future use */

	E_XSERVICE_AVC_SD_DIGITAL_TV 		= (0x16),		   	/*22  - Advanced Codec SD Digital service*/
	E_XSERVICE_AVC_SD_NVOD_TIME_SHIFT 	,	       			/*23  -  Advanced Codec SD Nvod time Shifted service*/
	E_XSERVICE_AVC_SD_NVOD_REFERENCE 	,	      		 	/*24  - Advanced Codec SD NVOD Reference service */

	E_XSERVICE_AVC_HD_DIGITAL_TV 		,          			/* 25 - Advanced Codec HD digital TV            */

	E_XSERVICE_AVC_HD_NVOD_TIME_SHIFTED ,   	   			/* 26 - Advanced Codec HD NVOD time-shifted service */
	E_XSERVICE_AVC_HD_NVOD_REFERENCE 	,          			/* 27 - Advanced Codec HD NVOD reference service    */
	/* 0x1C to 0x7F reserved for future use */

    /* 0x80 to 0xFE User defined Service type */
	E_XSERVICE_PURE_INTERACTIVE 		= (0x82),          /* 130 - Pure Interactive service     */
	E_XSERVICE_RECORDABLE_INTERACTIVE 	= (0x92),     	   /* 146 - Recordable Interactive service   */
	E_XSERVICE_BROADCASTER_DOWNLOAD 	= (0xC6),          /* 198 - Broadcaster Download            */
	E_XSERVICE_MULTIFEED_TYPE_1 		= (0xD3),	   	   /* 211- Multifeed type 1              */
	E_XSERVICE_MULTIFEED_TYPE_2					           /* 212 - Multifeed type 2           */

}X_SERVICE_TYPE;
/** @brief Confirm deletion value before actually deleting the event*/
typedef enum _XCATALOG_CONTENT_MOVE_STATE
{
    E_XCATALOG_CONTENT_MOVE_STATE_UNDEF   = 0,	        /*!< @brief Content in the internal disk */
	E_XCATALOG_CONTENT_MOVE_STATE_PREPARING ,			/*!< @brief Preparing to be copied */
	E_XCATALOG_CONTENT_MOVE_STATE_COPY_IN_PROGRESS,		/*!< @brief Copying in progress */
    E_XCATALOG_CONTENT_MOVE_STATE_POST_PROCESSING ,	    /*!< @brief Copying complete.Post processing */
    E_XCATALOG_CONTENT_MOVE_STATE_WAIT_FOR_PLAYBACK_END,/*!< @brief Copying complete.Being played from internal disk */
	E_XCATALOG_CONTENT_MOVE_STATE_COMPLETE,             /*!< @brief Copying Complete.In external Disk now*/
	E_XCATALOG_CONTENT_MOVE_STATE_LAST
#ifdef ENABLE_LP64_SUPPORT
    ,E_XCATALOG_CONTENT_MOVE_STATE_64BIT_LAST = 0xFFFFFFFFFFFFFFFFUL
#endif /* ENABLE_LP64_SUPPORT */
} XCATALOG_CONTENT_MOVE_STATE;

/*****************************************************************************/
/* Catalog filter and sort functions */
/** @addtogroup x37_catalog_filter_sort  */
/* @{ */
/** @brief Possible filtering options for a catalog. This type should contain one of the values for filtering.  */
typedef int XFILTER_FUNC_TYPE;

#define    E_XFILTER_NONE ((XFILTER_FUNC_TYPE)0)      /*!< @brief @generic Do not filter the catalog. */
#define    E_XFILTER_HIDDEN ((XFILTER_FUNC_TYPE)1)       /*!< @brief @generic Filter only programs that are not marked as hidden. */
#define	   E_XFILTER_RESERVED_1 ((XFILTER_FUNC_TYPE)2)   /* reserved for future use */
#define	   E_XFILTER_RESERVED_2 ((XFILTER_FUNC_TYPE)3)   /* reserved for future use */
#define    E_XFILTER_HIDDEN_ONLY ((XFILTER_FUNC_TYPE)4)  /*!< @brief @generic Filter only programs that are marked as hidden (the opposite of #E_XFILTER_HIDDEN) */
#define    E_XFILTER_RECORDED ((XFILTER_FUNC_TYPE)5)     /*!< @brief @generic Filter only programs that are on the disk. */
#define    E_XFILTER_BOOKED ((XFILTER_FUNC_TYPE)6)       /*!< @brief @generic Filter only programs in XTV Services that are not on the disk. */
#define    E_XFILTER_RECORD ((XFILTER_FUNC_TYPE)7)       /*!< @brief @generic Filter all programs that are within the record category (past, present, future). */
#define    E_XFILTER_REMIND ((XFILTER_FUNC_TYPE)8)       /*!< @brief @generic Filter all programs that are within the remind category (past, present, future). */
#define	   E_XFILTER_RESERVED_3 ((XFILTER_FUNC_TYPE)9)
#define    E_XFILTER_COPY ((XFILTER_FUNC_TYPE)10)         /*!< @brief @generic Filter all programs marked as "to be copied to VCR". */
#define    E_XFILTER_CLIENT ((XFILTER_FUNC_TYPE)11) /*!< @brief @generic Filter all programs that belong to the client owning the catalog. */
#define    E_XFILTER_SCHEDULE_EVENTS ((XFILTER_FUNC_TYPE)12) /*!< @brief @generic Filter all programs that were booked by clients and come from the schedule. Note that this excludes review buffer and manual recording programs. */
#define    E_XFILTER_VIEWED ((XFILTER_FUNC_TYPE)13)   /*!< @brief @generic Filter all viewed programs */
#define    E_XFILTER_REVIEW_BUFFER ((XFILTER_FUNC_TYPE)14)    /*!< @brief @generic Filter all review buffer programs. */
#define    E_XFILTER_SAVE_FROM_REVIEW_BUFFER ((XFILTER_FUNC_TYPE)15)  /*!< @brief @generic Filter all save from review buffer (SFRB) programs. */
#define E_XFILTER_GROUP_MEMBERS ((XFILTER_FUNC_TYPE) 16) /*!< @brief @generic Filters in programs which their E_XCATALOG_PROP_GROUP_PROGRAM_ID equals program_id given by XCATALOG_SetFilterData()  */
#define	E_XFILTER_RECORDED_BY_QUOTA ((XFILTER_FUNC_TYPE)19)/*!< @brief @generic Filters all programs that contain programs on the disk from a specific quota.
								The quota is set with the XCATALOG_SetFilterData().*/
#define	E_XFILTER_SERIES_LINK ((XFILTER_FUNC_TYPE)26)		/*!< @brief @generic Filter all program booked by series link. */
#define	E_XFILTER_BOOKED_RECORDED ((XFILTER_FUNC_TYPE)28)		/*!< @brief @generic Filter in all booked or recorded or currently recording events. */
#define	E_XFILTER_RECORD_AND_MARKED_DELETED ((XFILTER_FUNC_TYPE)48)	/*!< @brief @generic All items that are within the record category (past, present, future) and events
											marked for deletion */
#define	   E_XFILTER_EPG_ALL ((XFILTER_FUNC_TYPE)51) /*!< @brief @generic Filters in all programs which are relevant to the EPG. */
#define	E_XFILTER_BROADCAST ((XFILTER_FUNC_TYPE)52) /*!< @brief @generic Filters in all broadcasted programs - programs that reach the STB via satellite / cable.  */
#define	E_XFILTER_PULL_VOD ((XFILTER_FUNC_TYPE)53) /*!< @brief @generic Filter in IP-VOD programs */
#define	E_XFILTER_SEARCH_BY_PARAMS ((XFILTER_FUNC_TYPE)54) /*!< @brief @generic Filter according to given parameters, set by XCATALOG_VIEW_AddFilterParam functions.  */
#define	   E_XFILTER_IP_PROGRAMS ((XFILTER_FUNC_TYPE)55) /*!< @brief Filter in IP-programs */
#define	   E_XFILTER_IPVOD E_XFILTER_IP_PROGRAMS /* use of E_XFILTER_IPVOD should be obsolete */
#define	E_XFILTER_ALL_BY_QUOTA ((XFILTER_FUNC_TYPE)56) /*!< @brief @generic Filters all programs that contain programs on the disk from a specific quota.
								The quota is set with the XCATALOG_SetFilterData().*/
#define	   E_XFILTER_DOWNLOADED ((XFILTER_FUNC_TYPE)57) /*!< @brief Filter in Download events that are ready to play */
#define    E_XFILTER_FULLY_DOWNLOADED_NOT_VIEWED  ((XFILTER_FUNC_TYPE)58) /*!< @brief Filter in Download events that are ready to play and were not viewed yet */
#define	   E_XFILTER_STRATEGY_CIMP  ((XFILTER_FUNC_TYPE)59) /*!< @brief Filter in events with strategy CIMP */
#define    E_XFILTER_DOWNLOAD_BOOKED  ((XFILTER_FUNC_TYPE)60) /*!< @brief Booked Download events (complete filter to XFILTER_DOWNLOADED) */
#define    E_XFILTER_EPG_PDL ((XFILTER_FUNC_TYPE)61) /*!< @brief Filter in IP-Programs relevant to the EPG (exclude deleted and temporary items) */
#define	   E_XFILTER_BY_EVENT_STATUS ((XFILTER_FUNC_TYPE)62)/*!< @brief Filter in programs in the user quota based on the event status which
				was requested by the EPG. This takes a combination of events statuses as input:
				from the F_XEVENT_STATUS_FILTER_DATA bitmasks. The combination is set with XCATALOG_SetFilterData().*/
#define    E_XFILTER_MANUAL_RECORD_BY_EVENT_STATUS	((XFILTER_FUNC_TYPE)63) /*!< @brief Filter in manual recording (TBR) programs based on the event status which
				was requested by the EPG. This takes a combination of events statuses as input:
				from the F_XEVENT_STATUS_FILTER_DATA bitmasks. The combination is set with XCATALOG_SetFilterData().*/
#define    E_XFILTER_FULLY_DOWNLOADED_AND_FAILED	((XFILTER_FUNC_TYPE)64) /*!< @brief Filter in Fully downloaded and failed PDL assets only */
#define    E_XFILTER_ALL_BY_EVENT_STATUS	((XFILTER_FUNC_TYPE)65) /*!< @brief Filter in programs in the user quota and push events based on the event status which
				was requested by the EPG. This takes a combination of events statuses as input:
				from the F_XEVENT_STATUS_FILTER_DATA bitmasks. The combination is set with XCATALOG_SetFilterData().*/
#define    E_XFILTER_XPUSH_BY_EVENT_STATUS	((XFILTER_FUNC_TYPE)66) /*!< @brief Filter in the push events based on the event status which
				was requested by the EPG. This takes a combination of events statuses as input:
				from the F_XEVENT_STATUS_FILTER_DATA bitmasks. The combination is set with XCATALOG_SetFilterData().*/
#define	E_XFILTER_SERIES_BY_EVENT_STATUS ((XFILTER_FUNC_TYPE)67) /*!< @brief Filter in the series events based on the event status which
				was requested by the EPG. This takes a combination of events statuses as input:
				from the F_XEVENT_STATUS_FILTER_DATA bitmasks. The combination is set with XCATALOG_SetFilterData().*/
#define	E_XFILTER_REVIEW_BUFFER_BODY_ONLY ((XFILTER_FUNC_TYPE)68) /* To filter only RB body events*/
#define  E_XFILTER_REVIEW_BUFFER_LIVE_PAUSE_ONLY ((XFILTER_FUNC_TYPE)69) /* To filter only file 1 body events in RB split*/
//#define E_XFILTER_FULL_CATALOG_AND_TRANSCODE ((XFILTER_FUNC_TYPE)70)
#define  E_XFILTER_JOPA_NONE ((XFILTER_FUNC_TYPE)72)
#define  E_XFILTER_BY_OFFER_ID ((XFILTER_FUNC_TYPE)73)/*!< @brief @generic Filter in events with offer ID */
#define  E_XFILTER_AD_ASSET ((XFILTER_FUNC_TYPE)74)/*!< @brief @generic Filter in all ad events(all bdl events) */
#define  E_XFILTER_AD_ASSET_KEEP ((XFILTER_FUNC_TYPE)75)/*!< @brief @generic Filter in ad events with keep flag true */
#define  E_XFILTER_AD_ASSET_RECORDED ((XFILTER_FUNC_TYPE)76)/*!< @brief @generic Filter in all recorded ad events(all bdl events) */
#define  E_XFILTER_LAST		((XFILTER_FUNC_TYPE)77)


#define XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START 500   /*!< @brief  begining of range for project specifc filter types */

#define XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_END 1000   /*!< @brief  end of range for project specifc filter types */

#define XFILTER_FUNC_TYPE_INTERNAL_RANGE_START 1001   /*!< @brief  begining of range for internal filter types */

#define XFILTER_FUNC_TYPE_INTERNAL_RANGE_END 2000   /*!< @brief  end of range for internal filter types */
#define XFILTER_FUNC_TYPE_TRANSCODE_RANGE_START 2001

#define XFILTER_FUNC_TYPE_TRANSCODE_RANGE_END	2500


/*****************************************************************************/
/* Catalog sort functions */

/** @brief Possible sorting options for a catalog. This type should contain one of the values for sorting.  */
typedef int XSORT_FUNC_TYPE;

#define	    E_XSORT_NONE ((XSORT_FUNC_TYPE)0)   /*!< @brief @generic No sort is supplied. */
#define	    E_XSORT_TIME ((XSORT_FUNC_TYPE)1)   /*!< @brief @generic Sort by event scheduled start time (and logical channel ID). */
#define		E_XSORT_RESERVED_1 ((XSORT_FUNC_TYPE)2)   /* reserved for future use */
#define		E_XSORT_RESERVED_2 ((XSORT_FUNC_TYPE)3)   /* reserved for future use */
#define	    E_XSORT_COPY_INDEX ((XSORT_FUNC_TYPE)4) /*!< @brief @generic Sort by copy index. */
#define		E_XSORT_RESERVED_3 ((XSORT_FUNC_TYPE)5)
#define		E_XSORT_RESERVED_4 ((XSORT_FUNC_TYPE)6)
#define	    E_XSORT_ALPHABETICALLY ((XSORT_FUNC_TYPE)7) /*!< @brief @generic Sort alphabetically by event name. */
#define	    E_XSORT_TIME_EXTENDED ((XSORT_FUNC_TYPE)8)  /*!< @brief @generic Sort by event extended start time. */
#define		E_XSORT_SIGNUP_HANDLE ((XSORT_FUNC_TYPE)10) /*!< @brief @generic Sort by signup handle id, and start time of event*/
#define		E_XSORT_RESERVED_5 ((XSORT_FUNC_TYPE)11) /* reserved */
#define     E_XSORT_TIME_REVERSE ((XSORT_FUNC_TYPE)12) /*!< @brief @generic Sort by event scheduled start time (and logical channel ID) - reversed . */

#define XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START 500   /*!< @brief begining of range for project specifc sort types */

#define XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_END 1000   /*!< @brief end of range for project specifc sort types */

#define XSORT_FUNC_TYPE_INTERNAL_RANGE_START 1001   /*!< @brief begining of range for internal sort types */

#define XSORT_FUNC_TYPE_INTERNAL_RANGE_END 2000   /*!< @brief end of range for internal sort types */

/*****************************************************************************/
/* Catalog filter parameters */

/** @brief Possible extra parameters to be added to a filter function as an input.  */
typedef int XCATALOG_FILTER_PARAM;

#define XCATALOG_FILTER_PARAM_NONE ((XCATALOG_FILTER_PARAM)0)    /*!< @brief @generic invalid value */

#define XCATALOG_FILTER_PARAM_SECONDARY_FILTER_FUNC  ((XCATALOG_FILTER_PARAM)1)    /*!< @brief @generic Secondary filter type.
								In addition to other filtering parameters, filter out programs which are filtered out by this filter.
								Type:#XFILTER_FUNC_TYPE. Size: #XULONG
								Relevant to: #E_XFILTER_SEARCH_BY_PARAMS.  */

#define XCATALOG_FILTER_PARAM_PROJECT_SPECIFIC_RANGE_START 500   /*!< @brief begining of range for project specifc filter parameters values */

#define XCATALOG_FILTER_PARAM_PROJECT_SPECIFIC_RANGE_END 1000   /*!< @brief end of range for project specifc  filter parameters values */

#define XCATALOG_FILTER_PARAM_INTERNAL_RANGE_START 1001   /*!< @brief begining of range for internal filter parameters values */

#define XCATALOG_FILTER_PARAM_INTERNAL_RANGE_END 2000   /*!< @brief end of range for internal filter parameters values */


/*****************************************************************************/
/** @brief Event status bitmasks to be added to the E_XFILTER_BY_EVENT_STATUS filter function as input.  */

/*
	The below bitmasks F_XEVENT_STATUS_FILTER_DATA are the bit mask values
	that correspond to the  the actual event statuses from XEVENT_STATUS enum.

	For EG:
	The value F_XEVENT_STAT_FILTER_DATA_PARTIAL_RECORDING is generated by
	(1 << E_XEVENT_STAT_PARTIAL_RECORDING).
*/

/* start of F_XEVENT_STATUS_FILTER_DATA bitmasks*/
#define		F_XEVENT_STAT_FILTER_DATA_ILLEGAL						((XULONG)0x0001)
#define		F_XEVENT_STAT_FILTER_DATA_RECORD						((XULONG)0x0004)
#define		F_XEVENT_STAT_FILTER_DATA_RECORDING						((XULONG)0x0010)
#define		F_XEVENT_STAT_FILTER_DATA_PARTIAL_RECORDING				((XULONG)0x0020)
#define		F_XEVENT_STAT_FILTER_DATA_FAILED_RECORDING				((XULONG)0x0040)
#define		F_XEVENT_STAT_FILTER_DATA_RECORDED						((XULONG)0x0080)
#define		F_XEVENT_STAT_FILTER_DATA_PARTIAL_RECORDED				((XULONG)0x0100)
#define		F_XEVENT_STAT_FILTER_DATA_REMIND						((XULONG)0x0200)
#define		F_XEVENT_STAT_FILTER_DATA_REMINDED						((XULONG)0x0400)
#define		F_XEVENT_STAT_FILTER_DATA_REMINDER_FAILED				((XULONG)0x2000)
#define		F_XEVENT_STAT_FILTER_DATA_AUTOTUNE_STAT_TO_AUTOTUNE		((XULONG)0x4000)
#define		F_XEVENT_STAT_FILTER_DATA_AUTOTUNE_STAT_REMINDED		((XULONG)0x8000)
#define		F_XEVENT_STAT_FILTER_DATA_AUTOTUNE_STAT_AUTOTUNED		((XULONG)0x00010000)
#define		F_XEVENT_STAT_FILTER_DATA_AUTOTUNE_STAT_FAILED			((XULONG)0x00020000)
#define		F_XEVENT_STAT_FILTER_DATA_SUSPENDED_RECORDING			((XULONG)0x00040000)
#define		F_XEVENT_STAT_FILTER_DATA_FAILED_RECORDING_CORRUPTED	((XULONG)0x00080000)
#define		F_XEVENT_STAT_FILTER_DATA_RECORDING_IN_START_REQ	((XULONG)0x80000000)

/* end of F_XEVENT_STATUS_FILTER_DATA bitmasks */

/* @} */

/*****************************************************************************/
/** @addtogroup x37_catalog_prog_operations  */
/* @{ */
/** @brief Manual Recording Frequency used when booking a new manual recording and for the #E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY property. */
typedef enum XRECORD_MAN_FREQUENCY_{
    E_XRECORD_MAN_FREQUENCY_ONCE=0,  /*!< @brief No recurrence. */
    E_XRECORD_MAN_FREQUENCY_DAILY=1,  /*!< @brief Recurs every day. */
    E_XRECORD_MAN_FREQUENCY_WEEKLY=2,  /*!< @brief Recurs once a week. */
    E_XRECORD_MAN_FREQUENCY_MON_FRI=4,  /*!< @brief Recurs only on Monday through Friday. */
	E_XRECORD_MAN_FREQUENCY_SUN_THUR=5, /*!< @brief Recurs only on Sunday through Thursday. (Currently supported on HOT project only). */

	E_XRECORD_MAN_FREQUENCY_LAST
} E_XRECORD_MAN_FREQUENCY;

typedef XUSHORT    XRECORD_MAN_FREQUENCY; /*!< @brief Use values from the #E_XRECORD_MAN_FREQUENCY enum. The type is set to #XUSHORT because
										   the frequency is stored in the database as #XUSHORT. */
/* @} */

/** @addtogroup x37_catalog_search_operations */
/* @{ */
/** @brief substring search flags */
typedef enum F_XCATALOG_SUBSTRING_SEARCH_FLAGS_ {
    F_XCATALOG_SUBSTRING_SEARCH_NONE = 0x00,    /*!< @brief No flags. */

    F_XCATALOG_SUBSTRING_SEARCH_SORTED = 0x01,  /*!< @brief Optimize search - assume that the catalog is sorted by prop_num. */
    F_XCATALOG_SUBSTRING_SEARCH_MATCH_START = 0x02,     /*!< @brief Match the substring only at the beginning of the checked string. */
    F_XCATALOG_SUBSTRING_SEARCH_MATCH_CASE = 0x04,  /*!< @brief Match the substring only with a case-sensitive match. */
    F_XCATALOG_SUBSTRING_SEARCH_EMPHASIZE_CHAR = 0x08,      /*!< @brief Search for the substring only in the search area defined by special characters. */
    F_XCATALOG_SUBSTRING_SEARCH_MATCH_END = 0x10        /*!< @brief Match the substring only at the end of the checked string. */

} F_XCATALOG_SUBSTRING_SEARCH_FLAGS;

typedef XULONG      XCATALOG_SUBSTRING_SEARCH_FLAGS; /*!< @brief Bitwise OR of the #F_XCATALOG_SUBSTRING_SEARCH_FLAGS. */

/** @brief String match results from the string search function  */
typedef enum XCATALOG_STRING_SEARCH_RESULT_  {
	 E_XCATALOG_STRING_SEARCH_RESULT_NO_MATCH = 0,		/*!< @brief No match. */
	 E_XCATALOG_STRING_SEARCH_RESULT_SUBSTRING_MATCH = 1, /*!< @brief Substring or exact match . */
	 E_XCATALOG_STRING_SEARCH_RESULT_NEXT_MATCH = 2,		/*!< @brief No Substring or exact match, next match in catalog is returned. */

	 E_XCATALOG_STRING_SEARCH_RESULT_LAST
} XCATALOG_STRING_SEARCH_RESULT;
/* @} */

/** @addtogroup x37_catalog_data_operations  */
/* @{ */

/*****************************************************************************/
/** @brief These values describe the possible playback planner visibility states for #E_XCATALOG_PROP_PLANNER_VISIBILITY property*/
typedef enum XPLANNER_VISIBILITY_ {
	E_XPLANNER_VISIBILITY_NONE=0,
    E_XPLANNER_VISIBILITY_RECORD_START, /*!< @brief Visible immediately after recording started */
    E_XPLANNER_VISIBILITY_RECORD_END,  /*!< @brief Visible only after recording finished */
    E_XPLANNER_VISIBILITY_RECORD_SUCCESS,  /*!< @brief Visible only after recording finished successfully (event fully recorded) */
	E_XPLANNER_VISIBILITY_IN_TIME_WINODW, /*!< @brief Visible only during visibility window set by headend-
										   held in #E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME */

    E_XPLANNER_VISIBILITY_LAST /* enum last value */
} XPLANNER_VISIBILITY;

/** @brief The possible statuses for the guard time of a program. */
typedef enum E_XCATALOG_GUARD_TIME_ {
	E_XCATALOG_GUARD_TIME_UNDEF = 0,  /*!< @brief No guard time state. */
	E_XCATALOG_GUARD_TIME_START, /*!< @brief The event is before the beginning of the body state. */
    E_XCATALOG_GUARD_TIME_MIDDLE, /*!< @brief The event is in the body state. */
	E_XCATALOG_GUARD_TIME_END   /*!< @brief The event is after the end of the body state. */
} XCATALOG_GUARD_TIME;

/** @brief The possible history states for #E_XCATALOG_PROP_HISTORY_STATE  property*/
typedef enum XHISTORY_STATE_ {
    E_XHISTORY_STATE_UNDEF = 0,

    E_XHISTORY_STATE_TO_SAVE,    /*!< @brief  Preserve the event in history */
    E_XHISTORY_STATE_SAVING,     /*!< @brief  The event is being saved as history (content is being deleted, etc.) */
    E_XHISTORY_STATE_SAVED,     /*!< @brief  The event is saved as a "history only" */

    E_XHISTORY_STATE_LAST /* dummy - last enum value */
#ifdef ENABLE_LP64_SUPPORT
   ,E_XHISTORY_STATE_64BIT_LAST = 0xFFFFFFFFFFFFFFFFUL
#endif /* ENABLE_LP64_SUPPORT */

} XHISTORY_STATE;

/*****************************************************************************/

/** @addtogroup x37_catalog_prog_operations  */
/* @{ */

/** @brief Copy properties action types */
typedef enum XCATALOG_COPY_PROP_ACTION_
{
	E_XCATALOG_COPY_PROP_ACTION_NONE = 0, /*!< @brief  No action */

	E_XCATALOG_COPY_PROP_ACTION_UPGRADE, /*!< @brief Copy properties that are required for an "upgrade" of a reminder into a recording. */
	E_XCATALOG_COPY_PROP_ACTION_DOWNGRADE, /*!< @brief Copy properties that are required for a "downgrade" of recording into a reminder. */
	E_XCATALOG_COPY_PROP_ACTION_HISTORY, /*!< @brief Copy properties that are required for turning a recording or a reminder into a cancelled history event. */

	E_XCATALOG_COPY_PROP_ACTION_LAST/* dummy - last enum value */
}XCATALOG_COPY_PROP_ACTION;


/** @brief copy properties options action data */
typedef union XCATALOG_COPY_PROP_OPTIONS_DATA_ {
	XULONG reserved;
} XCATALOG_COPY_PROP_OPTIONS_DATA;

/** @brief copy properties options */
typedef struct XCATALOG_COPY_PROP_OPTIONS_
{
	XCATALOG_COPY_PROP_ACTION action; /*!< @brief Action type */
	XCATALOG_COPY_PROP_OPTIONS_DATA  action_data; /*!< @brief copy properties options action data */

} XCATALOG_COPY_PROP_OPTIONS;

typedef struct XCATALOG_TRANSCODE_PROPERTIES_
{
    XULONG transcode_profile_id;
    XUCHAR audio[MAX_LANG_NAME_LENGTH];
    XUCHAR subtitle[MAX_LANG_NAME_LENGTH];
    XULONG trans_signup_id;
    XULONG series_id;
}XCATALOG_TRANSCODE_PROPERTIES;

typedef struct XCATALOG_TRANSCODE_EVENT_PROPERTIES_
{
     XULONG source_progid;
     XULONG trans_progid;
     XCATALOG_TRANSCODE_PROPERTIES transcode_props;
}XCATALOG_TRANSCODE_EVENT_PROPERTIES;

typedef struct XCATALOG_TRANSCODE_SERIES_PROPERTIES_
{
     XULONG source_signup_id;
     XCATALOG_TRANSCODE_PROPERTIES transcode_props;
}XCATALOG_TRANSCODE_SERIES_PROPERTIES;


/* @} */
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



/*****************************************************************************/
/* XCATALOG functions section */
/** @addtogroup x37_catalog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Opens a new catalog.
    @param[out] pCat_handle  The handle for the new catalog.
    @param[in] cat_name  The name for the new catalog (used for debug purposes only). {SIZENULL SIZECONST(256)}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_Close()
*/
PUBFUNC XSTATUS XCATALOG_Open ( _in_out_ XCATHANDLE *pCat_handle                 /* \XRPC IN OUT*/,
			        _in_ const XUCHAR *cat_name                            /* \XRPC IN SIZENULL SIZECONST(XCATALOG_MAX_HANDLE_DESC_NAME) */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Closes a catalog .
    @param[in] cat_handle       The handle for the catalog. {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_Open()
*/
PUBFUNC XSTATUS XCATALOG_Close ( _in_ XCATHANDLE cat_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Associates a catalog with a client.
    @param[in] catHandle           The handle for the catalog to be connected. {HANDLE}
    @param[in] clientId         The ID of the client to connect to the catalog.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see XCATALOG_GetClient()
*/
PUBFUNC XSTATUS XCATALOG_SetClient(_in_ XCATHANDLE catHandle, _in_ XCLIENT_ID clientId);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the client associated with the specified catalog.
    @param[in] catHandle           The handle for the catalog to be connected.  {HANDLE}
    @param[out] pClientId       The ID for the client connected to the  catalog specified.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_SetClient()
*/
PUBFUNC XSTATUS XCATALOG_GetClient(_in_ XCATHANDLE catHandle                           /* \XRPC IN */ ,
                                   _out_ XCLIENT_ID *pClientId                          /* \XRPC OUT*/ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Locks the entire catalog, preventing other tasks from accessing the catalog.
    @param[in] cat_handle      The handle for the catalog. {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_Unlock()
*/
PUBFUNC XSTATUS XCATALOG_Lock ( _in_ XCATHANDLE cat_handle);
/*==========================================================================*/

#ifdef SEM_DEBUG
PUBFUNC XSTATUS DEBUG_XCATALOG_Lock (_in_ char       *File,
                                        _in_ XLONG      Line,
                                        _in_ XCATHANDLE cat_handle);
#define XCATALOG_Lock(_cat_handle) DEBUG_XCATALOG_Lock(__FILE__, __LINE__, _cat_handle)
#endif /* SEM_DEBUG */

/*===========================================================================*/
/** @brief Unlocks the entire catalog, allowing other tasks to access the catalog.
    @param[in] cat_handle      The handle for the catalog  {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_Lock()
*/
PUBFUNC XSTATUS XCATALOG_Unlock (_in_ XCATHANDLE cat_handle);
/*==========================================================================*/

#ifdef SEM_DEBUG
PUBFUNC XSTATUS DEBUG_XCATALOG_Unlock (_in_ char       *File,
                                          _in_ XLONG      Line,
                                          _in_ XCATHANDLE cat_handle);
#define XCATALOG_Unlock(_cat_handle)	DEBUG_XCATALOG_Unlock(__FILE__, __LINE__, _cat_handle)
#endif /* SEM_DEBUG */

/*===========================================================================*/
/** @brief Retrieves the number of entries in the given catalog.
    @param[in] cat_handle       The handle for the catalog  {HANDLE}
    @param[out] pNumEntries     The number of entries in the given catalog.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_GetNumItems( _in_  XCATHANDLE cat_handle,
                                     _out_ XULONG     *pNumEntries                 /* \XRPC OUT */ );
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_search_operations */
/* @{ */
/*===========================================================================*/
/** @brief Retrieves an item at a given index in the catalog handle.
    @param[in] cat_handle        The handle for the catalog. {HANDLE}
    @param[out] pProg_handle     The handle for the item at the given 'index'.
    @param[in] item_index             The index of the item in this catalog handle.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_GetIndex()
*/
PUBFUNC XSTATUS XCATALOG_GetItem( _in_  XCATHANDLE     cat_handle,
                                 _out_ XPROGHANDLE *pProg_handle                 /* \XRPC OUT */ ,
                                 _in_  XULONG         item_index);
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_prog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Retrieves the index of a given item within the catalog.
    @param[in] cat_handle       The handle for the catalog in which the index is requested. {HANDLE}
    @param[in] prog_handle      The handle for the item at the 'index'.
    @param[out] pIndex          The index of the item in this catalog handle.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 	XCATALOG_GetItem()
*/
PUBFUNC XSTATUS XCATALOG_GetIndex( _in_  XCATHANDLE     cat_handle,
                                  _in_  XPROGHANDLE prog_handle,
                                  _out_ XULONG         *pIndex                  /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Adds a new item to the supplied catalog handle.
    @param[in] cat_handle     The handle for the catalog. {HANDLE}
    @param[out] pProg_handle  Pointer to the handle for the new item.
    @param[in] pEvent_ref     Pointer to an identifier for the event within the schedule.
    @param[in] pTime          Pointer to the scheduled start time for the event.
    @param[in] duration       The duration of the event.
    @param[in] strategy       The booking strategy.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_FinishProcess(), XCATALOG_FinishProcessAll()

 	The new item is added as a temporary item until XCATALOG_FinishProcess() is called.

   @note These function parameters are mandatory for XTV Services functionality, and the EPG may call XCATALOG_FinishProcess()
 		  immediately after this call. However, we recommend that any properties set by the booking client at booking time
 		  be set prior to calling XCATALOG_FinishProcess().
*/
PUBFUNC XSTATUS XCATALOG_AddItem (
            _in_  XCATHANDLE        cat_handle,
            _out_ XPROGHANDLE    *pProg_handle                               /* \XRPC OUT */ ,
            _in_  XLOCATOR_EVENT    *pEvent_ref                              /* \XRPC IN */ ,
            _in_  XTIME             *pTime                                   /* \XRPC IN */ ,
            _in_  XDURATION         duration,
            _in_  XBOOKING_STRATEGY strategy);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Adds a new manual recording item to the current catalog.
    @param[in] cat_handle        The handle for the catalog. {HANDLE}
    @param[out] pProg_handle     The handle for the new item.
    @param[in] pEvent_ref        An identifier for the service of the event.
    @param[in] pTime             The scheduled start time for the event.
    @param[in] duration          The duration of the event.
    @param[in] strategy          The booking strategy.
    @param[in] Frequency         The manual recording frequencies.

    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_FinishProcess(), XCATALOG_FinishProcessAll()

	The new item is added as a temporary item until XCATALOG_FinishProcess() is called.

	@note See note in XCATALOG_AddItem().

*/
PUBFUNC XSTATUS XCATALOG_AddManualItem (
            _in_  XCATHANDLE        cat_handle,
            _out_ XPROGHANDLE    *pProg_handle                                  /* \XRPC OUT */ ,
            _in_  XLOCATOR_EVENT    *pEvent_ref                                 /* \XRPC IN */ ,
            _in_  XTIME             *pTime                                      /* \XRPC IN */ ,
            _in_  XDURATION         duration,
            _in_  XBOOKING_STRATEGY strategy,
            _in_  XRECORD_MAN_FREQUENCY Frequency);
/*==========================================================================*/

/*============================================================================*/
/** @brief Adds an item from existing review buffer content.
    @param[in] cat_handle    The handle for the catalog. {HANDLE}
    @param[in] prog_handle   The handle for the review buffer program whose content needs to be added.
    @param[out] pNew_prog_handle     Pointer to the handle for the newly added item.
			@note In the current implementation, the new program handle and the review buffer program handles are equal.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_FinishProcess(), XCATALOG_FinishProcessAll()

    The new item is added as a temporary item until XCATALOG_FinishProcess() is called.

    @note See note in XCATALOG_AddItem().
*/
XSTATUS XCATALOG_AddItemFromRB (
		_in_ XCATHANDLE cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_out_ XPROGHANDLE *pNew_prog_handle                                   /* \XRPC OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Adds a new IP_PROGRAM item to the supplied catalog handle.
    @param[in] cat_handle			The handle for the catalog. {HANDLE}
    @param[out] pProg_handle			Pointer to the handle for the new item.
    @param[in] pIp_program			Pointer to an identifier for the event within the IP_PROGRAM server.
    @param[in] pBooking_params		Pointer to IP_PROGRAM booking parameters.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value	if an error occurred.
    @see XCATALOG_FinishProcess(), XCATALOG_FinishProcessAll()

 	The new item is added as a temporary item until XCATALOG_FinishProcess() is called.

    @note These function parameters are mandatory for XTV Services functionality, and the EPG may call XCATALOG_FinishProcess()
 		  immediately after this call. However, we recommend that any properties set by the booking client at booking time
 		  be set prior to calling XCATALOG_FinishProcess().
*/
PUBFUNC XSTATUS XCATALOG_AddIpProgramItem (
	   _in_  XCATHANDLE			cat_handle,
	   _out_ XPROGHANDLE		*pProg_handle		/* \XRPC OUT */,
	   _in_  XLOCATOR_IP_PROGRAM    *pIp_program		/* \XRPC IN */ ,
	   _in_  XIP_PROGRAM_BOOKING_PARAMS *pBooking_params /* \XRPC IN */);
/*==========================================================================*/

#ifdef XTVSER_FEATURE_EMD_SUPPORT
PUBFUNC XSTATUS XCATALOG_AddIpProgramItemEx (_in_  XCATHANDLE			cat_handle,
	 _in_ XPROGRAM_ID prog_id,
	 _out_ XPROGHANDLE		*pProg_handle,
	 _in_  XLOCATOR_IP_PROGRAM    *pIp_vod_loc,
	 _in_  XIP_PROGRAM_BOOKING_PARAMS *pBooking_params);
PUBFUNC XSTATUS XCATALOG_CommitDeleteItemEx( _in_ XCATHANDLE     cat_handle, _in_ XPROGHANDLE prog_handle);
#endif


/*===========================================================================*/
/** @brief Initiates a process of changing a program.
    @param[in] cat_handle       The handle for the catalog.  {HANDLE}
    @param[in] prog_handle      The handle for the item that is about to be changed.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_FinishProcess(), XCATALOG_FinishProcessAll()

 	Some of the changes made to the program after this function has been called do not affect the
 	XTV Services internal processing until XCATALOG_FinishProcess() is called for the program. See @ref change_process
*/
PUBFUNC XSTATUS XCATALOG_StartProcess ( _in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Finishes processing the changes that have been made to a program since XCATALOG_StartProcess() has been called.
    @param[in] cat_handle       The handle for the catalog. {HANDLE}
    @param[in] prog_handle      The handle for the item that was added or changed.
    @param[in] do_commit        Whether changes should be committed (for add - event added) or undone (for add - event removed).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_StartProcess(), XCATALOG_FinishProcessAll()

 	This function should be called after an item has been added or after XCATALOG_StartProcess() has been called.
	If an event with the same event reference or IP program reference is already booked, for the same destination,
	then the function will fail.
*/
PUBFUNC XSTATUS XCATALOG_FinishProcess (_in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XBOOL do_commit);
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Finishes processing the changes that have been made to programs in a catalog that has been newly added, or
 	XCATALOG_StartProcess() has been called for them.
    @param[in] cat_handle    The handle for the catalog. {HANDLE}
    @param[in] do_commit   Whether changes should be committed (for a new event - event added) or undone (for a new event - event removed).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XCATALOG_StartProcess(), XCATALOG_FinishProcess()

    @note This function should be called for a catalog that contains
	  	  only bookings that belong to the calling client; otherwise it may
		  interfere with another client's catalog operations.
*/
PUBFUNC XSTATUS XCATALOG_FinishProcessAll (_in_ XCATHANDLE cat_handle, _in_ XBOOL do_commit);
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_prog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Frees a program handle.
    @param[in] cat_handle       The handle for the catalog.  {HANDLE}
    @param[in] prog_handle      The handle to free.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	This function should be called when finishing working with the current program handle.
*/
PUBFUNC XSTATUS XCATALOG_FreeProgramHandle (
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle );
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Filters the items in XTV Services to create a smaller catalog, and sorts its contents.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] filter_type   The criteria used to filter XTV Services items.  #E_XFILTER_NONE if there is no change to the current filter.
    @param[in] sort_type     The criteria to use to sort the catalog items.  #E_XSORT_NONE if there is no change to the current sort.
    @return #XSTATUS_OK             Upon successful completion
    @return other #XSTATUS value If an error occurred
    @see XCATALOG_SetFilterData(), XCATALOG_GetFilterData()
	@note In order to unfilter a filtered catalog, the filter #E_XFILTER_ALL may be used. (This filter is currently
	 	  implemented only in the HOT project).
*/
PUBFUNC XSTATUS XCATALOG_FilterSortType(
            _in_ XCATHANDLE         cat_handle,
            _in_ XFILTER_FUNC_TYPE filter_type,
            _in_ XSORT_FUNC_TYPE   sort_type);
/*==========================================================================*/
/* @} */

/*****************************************************************************/
/* CATALOG find functions */

/** @addtogroup x37_catalog_search_operations */
/* @{ */
/*===========================================================================*/
/** @brief Searches the items in the catalog and finds the first item that would appear if the catalog was sorted according
  		   to the given sort.
    @param[in] cat_handle     The handle for the catalog. {HANDLE}
    @param[in] sort_type      The criteria used to sort the catalog items, #E_XSORT_NONE in order to use the
  						 catalog sort.
    @param[in] pProg_handle  Pointer to the first item in the catalog according to the sort type given.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XINFO_ERR_NO_SUCH_PROG	if no item found
    @return Other #XSTATUS value if an error occurred.
    @see  XCATALOG_FindNextType(), XCATALOG_FindPrevType()
*/
PUBFUNC XSTATUS XCATALOG_FindFirstType (
            _in_  XCATHANDLE       cat_handle,
            _in_  XSORT_FUNC_TYPE sort_type,
            _out_ XPROGHANDLE   *pProg_handle                                     /* \XRPC OUT */ ) ;
/*==========================================================================*/

/*===========================================================================*/
/** @brief Searches through the items in the catalog and finds the
                next item that would appear if the catalog was sorted according
  				to the given sort.
    @param[in] cat_handle   The handle for the catalog.  {HANDLE}
    @param[in] sort_type    How to sort the catalog items, #E_XSORT_NONE in order to use the
  						catalog sort.
    @param[in] prog_old     The previous item in the sort order.
    @param[out] pProg_new   The next item in the sort order.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XINFO_ERR_NO_SUCH_PROG	if next item doesn't exist.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_FindFirstType(), XCATALOG_FindPrevType()
*/
PUBFUNC XSTATUS XCATALOG_FindNextType (
            _in_  XCATHANDLE       cat_handle,
            _in_  XSORT_FUNC_TYPE sort_type,
            _in_  XPROGHANDLE   prog_old,
            _out_ XPROGHANDLE   *pProg_new                                      /* \XRPC OUT */ ) ;
/*==========================================================================*/

/*===========================================================================*/
/** @brief Searches through the items in the catalog and finds the
                previous item that would appear if the catalog was sorted according
  				to the given sort.
    @param[in] cat_handle   The handle for the catalog.  {HANDLE}
    @param[in] sort_type    How to sort the catalog items, #E_XSORT_NONE in order to use the
  						catalog sort.
    @param[in] prog_old     The previous item in the sort order.
    @param[out] pProg_new   The next item in the sort order.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XINFO_ERR_NO_SUCH_PROG	if previous item doesn't exist.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_FindFirstType(), XCATALOG_FindNextType()
*/
PUBFUNC XSTATUS XCATALOG_FindPrevType (XCATHANDLE cat_handle,
                                       XSORT_FUNC_TYPE sort_type,
                                       XPROGHANDLE prog_old,
                                       XPROGHANDLE *pProg_new                   /* \XRPC OUT */ );
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Sets extra data to which filtering will be applied.
    @param[in] cat_handle   The handle for the catalog.  {HANDLE}
    @param[in] data      The extra data to use for filtering.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XCATALOG_GetFilterData(), XCATALOG_FilterSortType()

	Filter is refreshed automatically after changing the data.
*/
PUBFUNC XSTATUS XCATALOG_SetFilterData ( _in_ XCATHANDLE cat_handle,
                                      _in_ XULONG data);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the extra data to which filtering of the catalog is currently applied.
    @param[in] cat_handle   The handle for the catalog. {HANDLE}
    @param[out] pData    Pointer to the extra data used for filtering. {SIZECONST(XCLIENT_APP_DATA_EXTENDED_LEN)}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XCATALOG_SetFilterData(), XCATALOG_FilterSortType()
*/
PUBFUNC XSTATUS XCATALOG_GetFilterData ( _in_  XCATHANDLE  cat_handle,
                                      _out_ XULONG *pData                     /* \XRPC IN OUT SIZECONST(XCLIENT_APP_DATA_EXTENDED_LEN) */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Add a string filter parameter to a Catalog view.
    @param[in] cat_handle		The handle for the catalog   {HANDLE}
    @param[in] filter_param		Sign which filter parameter to be set.
    @param[in] filter_param_str	The string to be set.
    @param[in] is_last			Whether this ihs the last parameter to be set. For performance reasons,
								the view will be refreshed only	when setting the last parameter.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_VIEW_AddFilterParamString( _in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_in_ const XUCHAR*  filter_param_str /* \XRPC IN SIZENULL SIZECONST(256) */,
													_in_ XBOOL is_last);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Add a ulong filter parameter to a Catalog view.
    @param[in] cat_handle   The handle for the catalog   {HANDLE}
    @param[in] filter_param  Sign which filter parameter to be set.
    @param[in] filter_param_ulong  The ulong value to be set.
    @param[in] is_last			Whether this is the last parameter to be set. For performance reasons,
								the view will be refreshed only	when setting the last parameter.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_VIEW_AddFilterParamUlong(	_in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_in_ XULONG  filter_param_ulong,
													_in_ XBOOL is_last);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Add a Boolean filter parameter to a Catalog view.
    @param[in] cat_handle   The handle for the catalog   {HANDLE}
    @param[in] filter_param  Sign which filter parameter to be set.
    @param[in] filter_param_bool  The Boolean value to be set.
    @param[in] is_last			Whether this is the last parameter to be set. For performance reasons,
								the view will be refreshed only	when setting the last parameter.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_VIEW_AddFilterParamBool(	_in_ XCATHANDLE cat_handle,
													_in_ XCATALOG_FILTER_PARAM filter_param,
													_in_ XBOOL filter_param_bool,
													_in_ XBOOL is_last);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Remove a filter parameter. Events will not be filtered according this parameter.
    @param[in] cat_handle   The handle for the catalog   {HANDLE}
    @param[in] filter_param  Sign which filter parameter to be removed.
    @param[in] is_last			Whether this is the last parameter to be set. For performance reasons,
								the view will be refreshed only	when setting the last parameter.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_VIEW_RemoveFilterParam(_in_ XCATHANDLE cat_handle,
												_in_ XCATALOG_FILTER_PARAM filter_param,
												_in_ XBOOL is_last);
/*==========================================================================*/

/* @} */

/** @addtogroup x37_catalog_search_operations */
/* @{ */
/*===========================================================================*/
/** @brief Returns the handle associated with the ProgramID specified.
    @param[in] cat_handle     The handle for the catalog. {HANDLE}
    @param[out] pProg_handle  Pointer to the handle for the item specified.
    @param[in] id             The ProgramID to find.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XCATALOG_WARN_DIDNT_FIND_BY_ID	if program id not found in the catalog.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_FindById ( _in_  XCATHANDLE     cat_handle,
                                   _out_ XPROGHANDLE *pProg_handle               /* \XRPC OUT */ ,
                                   _in_  XPROGRAM_ID    id);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the handle associated with the E_XCATALOG_PROP_PPVMAN_ID specified.
    @param[in] cat_handle     The handle for the catalog. {HANDLE}
    @param[in] id             The ProgramID to find.
	@param[out] pNum_items_found Number of handles found, which shall not exceed #XCATALOG_MAX_SAME_REF_ITEMS.
	@param[out] pProg_handle   Pointer to the search results array, which contains program handles of events that matches the criteria. {SIZEPARAM(pNum_items_found) SIZECONST(XCATALOG_MAX_SAME_PPVID_PROGRAM_ITEMS)}
							   @note The array is allocated by the caller, and its size must be at least #XCATALOG_MAX_SAME_PPVID_PROGRAM_ITEMS.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XCATALOG_WARN_DIDNT_FIND_BY_ID	if program id not found in the catalog.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_FindByPPVmanIDAll(_in_ XCATHANDLE cat_handle,
												_in_ XPPVMAN_ID		 id,
												_out_ XULONG  *pNum_items_found/* \XRPC OUT */,
												_out_ XPROGHANDLE	*pProg_handle/* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the handle of the first event found with the specified pEvent_ref.
    @param[in] cat_handle     The handle for the catalog. {HANDLE}
    @param[out] pProg_handle  Pointer to the handle for the specified item.
    @param[in] pEvent_ref     Pointer to the reference of the event to find.
    @param[in] pTime          Pointer to the approximate broadcast time for the event.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XCATALOG_WARN_DIDNT_FIND_BY_REF	if program with the specified event reference not found in the catalog.
    @return Other #XSTATUS value if an error occurred.
    @see  XCATALOG_FindByRefAll()

    @note The #XTIME* parameter is used as an extra event identifier in case
          the event described by the #XLOCATOR_EVENT is a past event.
*/
PUBFUNC XSTATUS XCATALOG_FindByRef (
        _in_  XCATHANDLE     cat_handle,
        _out_ XPROGHANDLE *pProg_handle                                         /* \XRPC OUT */ ,
        _in_  XLOCATOR_EVENT *pEvent_ref                                        /* \XRPC IN */,
        _in_  XTIME          *pTime                                             /* \XRPC IN */ );

/*==========================================================================*/



#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS XCATALOG_FindByTime(
			_in_	XCATHANDLE cat_handle,
            _out_	XPROGHANDLE *prog_handle,
            _in_	XLOCATOR_EVENT *event_ref,
			_in_ 	XTIME *pTime);
#endif

#ifdef XTVSER_DAI_BDL_DELIVERY
PUBFUNC XSTATUS XCATALOG_FindByUpid(XCATHANDLE cat_handle,
                                  XPROGHANDLE *prog_handle,
                                  XULONG upid);

#endif
/*===========================================================================*/
/** @brief Retrieves an array of program handles whose event reference matches the event locator given.
	 @param[in] cat_handle   The handle for the catalog. {HANDLE}
	 @param[in] pEvent_ref  Pointer to the event reference to find.
     @param[in] pTime       Pointer to the approximate broadcast time for the event.
	 @param[out] pNum_items_found Number of handles found, which shall not exceed #XCATALOG_MAX_SAME_REF_ITEMS.
	 @param[out] pProg_handle   Pointer to the search results array, which contains program handles of events that matches the criteria. {SIZEPARAM(pNum_items_found) SIZECONST(XCATALOG_MAX_SAME_REF_ITEMS)}
								@note The array is allocated by the caller, and its size must be at least #XCATALOG_MAX_SAME_REF_ITEMS.
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
     @see  XCATALOG_FindByRef()

     @note The #XTIME* parameter is used as an extra event identifier in case
          the event described by the #XLOCATOR_EVENT is a past event.
*/
PUBFUNC XSTATUS XCATALOG_FindByRefAll(
        _in_  XCATHANDLE     cat_handle,
        _in_  XLOCATOR_EVENT *pEvent_ref                                          /* \XRPC IN */ ,
        _in_  XTIME          *pTime                                               /* \XRPC IN */ ,
        _out_ int            *pNum_items_found                                    /* \XRPC OUT */ ,
        _out_ XPROGHANDLE    *pProg_handle                                        /* \XRPC OUT */  );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves an array of program handles whose IP_PROGRAM locator matches the given IP_PROGRAM locator.
  	 @param[in] cat_handle			The handle for the catalog. {HANDLE}
	 @param[in] pIp_program			Pointer to the IP_PROGRAM locator to find.
	 @param[out] pNum_items_found	Number of handles found, which shall not exceed #XCATALOG_MAX_SAME_IP_PROGRAM_LOC_ITEMS.
	 @param[out] pProg_handle		Pointer to the search results array, which contains program handles of entries that matches the criteria. {SIZEPARAM(pNum_items_found) SIZECONST(XCATALOG_MAX_SAME_IP_PROGRAM_LOC_ITEMS)}
	 								@note The array is allocated by the caller, and its size must be at least #XCATALOG_MAX_SAME_IP_PROGRAM_LOC_ITEMS.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value	if an error occurred.
    @see  XCATALOG_FindByRefAll()
*/
PUBFUNC XSTATUS XCATALOG_FindByIpProgramLoc(
	_in_  XCATHANDLE		cat_handle,
	_in_  XLOCATOR_IP_PROGRAM	*pIp_program			/* \XRPC IN */ ,
	_out_ int				*pNum_items_found		/* \XRPC OUT */,
	_out_ XPROGHANDLE		*pProg_handle			/* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Searches the catalog for the first or the next program that contains a
  		   substring in the property prop_num.
    @param[in] cat_handle       The handle for the catalog  {HANDLE}
    @param[out] pProg_handle    The returned program handle
    @param[in] prop_num         The property to test if it matches the substring
    @param[in] pSub_string       The substring to search
    @param[in] prev_prog_handle   #XPROGHANDLE_ILLEGAL if need to search for the first
									matching program, or the handle for the previous found program
									if need to search for the next matching program
    @param[in] flags      a bitwise OR of #F_XCATALOG_SUBSTRING_SEARCH_FLAGS values
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	The substring is tested to match part of the
    string property prop_num according to the specified flags.
*/
PUBFUNC XSTATUS XCATALOG_FindByPropSubstring(_in_ XCATHANDLE		cat_handle,
	_out_ XPROGHANDLE	*pProg_handle                                            /* \XRPC OUT */ ,
	 _in_ XCATALOG_PROP	prop_num,
	_in_ XUCHAR			*pSub_string                                             /* \XRPC IN */ ,
	 _in_ XPROGHANDLE	prev_prog_handle,
	 _in_ XCATALOG_SUBSTRING_SEARCH_FLAGS	flags);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Searches the catalog for the first or next program that contains a
  		    match string in the property prop_num according to the specified flags and returns whether the match is exact
			(i.e. substring) or next event in catalog.
    @param[in] cat_handle       The handle for the catalog  {HANDLE}
	@param[out] pProg_handle    The returned program handle
	@param[out] match      one of the #XCATALOG_STRING_SEARCH_RESULT values
    @param[in] prop_num         The property to test if it matches the match-string
    @param[in] pMatch_string       The match-string to search
    @param[in] prev_prog_handle   #XPROGHANDLE_ILLEGAL if need to search for the first
									matching program, or the handle for the previous found program
									if need to search for the next matching program
    @param[in] flags      a bitwise OR of #F_XCATALOG_SUBSTRING_SEARCH_FLAGS values
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

*/
PUBFUNC XSTATUS XCATALOG_FindByPropMatchString(_in_ XCATHANDLE		cat_handle,
	_out_ XPROGHANDLE	*pProg_handle /* \XRPC OUT */,
	_out_ XCATALOG_STRING_SEARCH_RESULT *match /* \XRPC OUT */,
	_in_ XCATALOG_PROP	prop_num,
	_in_ XUCHAR			*pMatch_string  /* \XRPC IN */ ,
	 _in_ XPROGHANDLE	prev_prog_handle,
	 _in_ XCATALOG_SUBSTRING_SEARCH_FLAGS	flags);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves an array of program handles that are related to the specified destination
 	(currently implemented for foreground recordings).
    @param[in] cat_handle   The handle for the catalog. {HANDLE}
    @param[in] pDest	       The destination of the programs being searched.
    @param[out] pNum_items_found The number of handles found. This number shall not exceed #XCATALOG_MAX_SAME_DEST_RECORDINGS.
    @param[out] pProg_handle:    The pointer to the search results array containing program handles of events that match the criteria. {SIZEPARAM(pNum_items_found) SIZECONST(XCATALOG_MAX_SAME_DEST_RECORDINGS)}
                            @note The array is allocated by the caller, and its size must be at least #XCATALOG_MAX_SAME_DEST_RECORDINGS
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_FindRecordingByDest(
        _in_  XCATHANDLE     cat_handle,
        _in_  XLOCATOR 		 *pDest                                                    /* \XRPC IN */ ,
        _out_ int            *pNum_items_found                                         /* \XRPC OUT */ ,
        _out_ XPROGHANDLE    *pProg_handle                                             /* \XRPC OUT */ );
/*==========================================================================*/


/* @} */


/*****************************************************************************/
/* CATALOG Get and Set properties */

/*===========================================================================*/
/** @addtogroup x37_catalog_operations  */
/* @{ */
/** @brief Returns the size and type of a specific property.
    @param[in] cat_handle    The handle for the catalog  {HANDLE}
    @param[in] prop_num       The property for which information is requested
    @param[out] pNum_items    The number of items contained by the property.@n
				For regular numeric properties: pNum_items is 1.@n
				For array properties: pNum_items is the array size and the type is numeric.@n
				For string properties: pNum_items is the maximum number of characters in the string.@n
    @param[out] pProp_type    The type of the property requested.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_GetPropertyInfo (
            _in_  XCATHANDLE             cat_handle,
			_in_ XCATALOG_PROP prop_num,
			_out_ XUSHORT *pNum_items                            /* \XRPC OUT */ ,
			_out_ XPROP_TYPE *pProp_type                         /* \XRPC OUT */ );
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_data_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Sets a data property for the specified program handle.
    @param[in] cat_handle    The handle for the catalog.   {HANDLE}
    @param[in] prog_handle   The handle for the item to be updated.
    @param[in] prop_num      The property to set.
    @param[in,out] pData     The new data for that property.
         				The length field of the XDATA* parameter that is passed in is the length of pData -> data,
 						it should not exceed maximum length of the property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  	XCATALOG_GetPropData(), XCATALOG_SetPropBool(),XCATALOG_SetPropNumber(),
  		XCATALOG_SetPropString()
*/
PUBFUNC XSTATUS XCATALOG_SetPropData(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP prop_num,
            _in_out_ XCDATA         *pData                                            /* \XRPC IN */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a null-terminated string property for the specified program handle.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   The handle for the item to be updated.
    @param[in] prop_num      The property to set.
    @param[in] str           The new data for that property (the maximum length  depends on the property). {SIZENULL SIZECONST(256)}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 	XCATALOG_GetPropString(), XCATALOG_SetPropBool(),XCATALOG_SetPropData(),
  		XCATALOG_SetPropNumber(),XCATALOG_SetPropLong(),
		XCATALOG_SetPropShort(),XCATALOG_SetPropChar(),XCATALOG_SetPropXI64()
*/
PUBFUNC XSTATUS XCATALOG_SetPropString(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP  prop_num,
            _in_ XUCHAR         *str                                             /* \XRPC IN SIZENULL SIZECONST(256) */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a numeric property for the specified program handle.
    @param[in] cat_handle    The handle for the catalog.   {HANDLE}
    @param[in] prog_handle   The handle for the item to be updated.
    @param[in] prop_num      The property to set.
    @param[in] val           The new data for that property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  	XCATALOG_GetPropNumber(), XCATALOG_SetPropBool(),XCATALOG_SetPropData(),
	XCATALOG_SetPropString(),XCATALOG_SetPropLong(),
	XCATALOG_SetPropShort(),XCATALOG_SetPropChar(),XCATALOG_SetPropXI64()

	@note The data referred by val should be in the actual size of the numeric property to be set. For example, if setting a property of
  	size #XUSHORT, then the type of val should also be #XUSHORT.
*/
PUBFUNC XSTATUS XCATALOG_SetPropNumber(
        _in_ XCATHANDLE     cat_handle,
        _in_ XPROGHANDLE prog_handle,
        _in_ XCATALOG_PROP prop_num,
        _in_ XULONG         val);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a Boolean property for the program handle specified.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   The handle for the item to be updated.
    @param[in] prop_num      The property to set.
    @param[in] val           The new data for that property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  	XCATALOG_GetPropBool(), XCATALOG_SetPropData(),XCATALOG_SetPropNumber(),
	XCATALOG_SetPropString(),XCATALOG_SetPropLong(),
	XCATALOG_SetPropShort(),XCATALOG_SetPropChar(),XCATALOG_SetPropXI64()
*/
XSTATUS XCATALOG_SetPropBool (
	   		_in_  XCATHANDLE     cat_handle,
			_in_  XPROGHANDLE prog_handle,
			_in_  XCATALOG_PROP prop_num,
   			_in_  XBOOL          val);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a char property for the specified program handle.
@param[in] cat_handle    The handle for the catalog.   {HANDLE}
@param[in] prog_handle   The handle for the item to be updated.
@param[in] prop_num      The property to set.
@param[in] val           The new data for that property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see  	XCATALOG_GetPropChar(), XCATALOG_SetPropBool(),XCATALOG_SetPropData(),
XCATALOG_SetPropNumber(),XCATALOG_SetPropString(),
XCATALOG_SetPropShort(),XCATALOG_SetPropXI64(),
XCATALOG_SetPropLong()
*/
PUBFUNC XSTATUS XCATALOG_SetPropChar(
									 _in_ XCATHANDLE     cat_handle,
									 _in_ XPROGHANDLE prog_handle,
									 _in_ XCATALOG_PROP prop_num,
									 _in_ XUCHAR         val);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a short property for the specified program handle.
@param[in] cat_handle    The handle for the catalog.   {HANDLE}
@param[in] prog_handle   The handle for the item to be updated.
@param[in] prop_num      The property to set.
@param[in] val           The new data for that property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see  	XCATALOG_GetPropShort(), XCATALOG_SetPropBool(),XCATALOG_SetPropData(),
XCATALOG_SetPropNumber(),XCATALOG_SetPropString(),
XCATALOG_SetPropChar(),XCATALOG_SetPropXI64(),
XCATALOG_SetPropLong()
*/
PUBFUNC XSTATUS XCATALOG_SetPropShort(
									  _in_ XCATHANDLE     cat_handle,
									  _in_ XPROGHANDLE prog_handle,
									  _in_ XCATALOG_PROP prop_num,
									  _in_ XUSHORT         val);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a long property for the specified program handle.
@param[in] cat_handle    The handle for the catalog.   {HANDLE}
@param[in] prog_handle   The handle for the item to be updated.
@param[in] prop_num      The property to set.
@param[in] val           The new data for that property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see  	XCATALOG_GetPropLong(),XCATALOG_SetPropShort(), XCATALOG_SetPropBool(),XCATALOG_SetPropData(),
XCATALOG_SetPropNumber(),XCATALOG_SetPropString(),
XCATALOG_SetPropChar(),XCATALOG_SetPropXI64(),
XCATALOG_SetPropLong()
*/
PUBFUNC XSTATUS XCATALOG_SetPropLong(
									  _in_ XCATHANDLE     cat_handle,
									  _in_ XPROGHANDLE prog_handle,
									  _in_ XCATALOG_PROP prop_num,
									  _in_ XULONG         val);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a XI64 property for the specified program handle.
@param[in] cat_handle    The handle for the catalog.  {HANDLE}
@param[in] prog_handle   The handle for the item to be updated.
@param[in] prop_num      The property to set.
@param[in] pVal          The new data for that property .
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see 	XCATALOG_GetPropXI64(),XCATALOG_SetPropBool(),XCATALOG_SetPropData(),
XCATALOG_SetPropNumber(),XCATALOG_SetPropString(),
XCATALOG_SetPropChar(),XCATALOG_SetPropShort(),
XCATALOG_SetPropLong()
*/
PUBFUNC XSTATUS XCATALOG_SetPropXI64(
									 _in_ XCATHANDLE     cat_handle,
									 _in_ XPROGHANDLE prog_handle,
									 _in_ XCATALOG_PROP  prop_num,
									 _in_ XI64* pVal	 /* \XRPC IN */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a data property for the specified program.
    @param[in] cat_handle    The handle for the catalog   {HANDLE}
    @param[in] prog_handle   The handle for the program
    @param[in] prop_num      The property to get.
    @param[in,out] pData     The current data for that property.
          				The length field of the XDATA* parameter that is passed in by the caller is the available space for data as
 						allocated by the caller and should not exceed the maximum length of the property.
  						The value returned is the maximum length of the property and not the length of the actual content.
						XCATALOG is responsible for not using more than the available
						space as specified by that field.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  	XCATALOG_SetPropData(), XCATALOG_GetPropBool(),XCATALOG_GetPropData(),
  		XCATALOG_GetPropString()
*/
PUBFUNC XSTATUS XCATALOG_GetPropData(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _in_out_ XDATA          *pData                                         /* \XRPC IN OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a null-terminated string property for the specified program.
    @param[in] cat_handle    The handle for the catalog  {HANDLE}
    @param[in] prog_handle   The handle for the program
    @param[in] prop_num      The property to get.
    @param[in] str           The string contained in the property (max length depends on the property) {SIZENULL SIZECONST(XCLIENT_APP_DATA_EXTENDED_LEN)}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XCATALOG_SetPropString(), XCATALOG_GetPropBool(),XCATALOG_GetPropData(),
  		XCATALOG_GetPropNumber(),XCATALOG_GetPropLong(),
		XCATALOG_GetPropShort(),XCATALOG_GetPropChar(),
		XCATALOG_GetPropXI64()
*/
PUBFUNC XSTATUS XCATALOG_GetPropString(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP prop_num,
            _out_ XUCHAR         *str                                          /* \XRPC OUT SIZENULL SIZECONST(XCLIENT_APP_DATA_EXTENDED_LEN) */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a numeric property for the specified program.
    @param[in] cat_handle    The handle for the catalog. {HANDLE}
    @param[in] prog_handle   The handle for the program.
    @param[in] prop_num      The property to get.
    @param[out] pVal         The value of the given property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  	XCATALOG_SetPropNumber(), XCATALOG_GetPropBool(),XCATALOG_GetPropData(),
	XCATALOG_GetPropString(),,XCATALOG_GetPropLong(),
	XCATALOG_GetPropShort(),XCATALOG_GetPropChar(),
	XCATALOG_GetPropXI64()

    @note The size of the memory referred to by *pVal should be the same as the actual size of the property. For example, if the property
  	is of size #XUSHORT, then the pVal should actually point to an #XUSHORT variable and not to an #XULONG variable.
*/
PUBFUNC XSTATUS XCATALOG_GetPropNumber(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XULONG         *pVal                                       /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a Boolean property for the specified program.
    @param[in] cat_handle    The handle for the catalog  {HANDLE}
    @param[in] prog_handle   The handle for the program
    @param[in] prop_num      The property to get.
    @param[out] pVal         The value of the given property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XCATALOG_SetPropBool(), XCATALOG_GetPropData(), XCATALOG_GetPropNumber(),
	XCATALOG_GetPropString(),,XCATALOG_GetPropLong(),
	XCATALOG_GetPropShort(),XCATALOG_GetPropChar(),
	XCATALOG_GetPropXI64()
*/
XSTATUS XCATALOG_GetPropBool (
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_in_  XCATALOG_PROP prop_num,
		_out_ XBOOL          *pVal                                          /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a char property for the specified program.
@param[in] cat_handle    The handle for the catalog. {HANDLE}
@param[in] prog_handle   The handle for the program.
@param[in] prop_num      The property to get.
@param[out] pVal         The value of the given property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see  	XCATALOG_SetPropChar(), XCATALOG_GetPropBool(),XCATALOG_GetPropData(),
XCATALOG_GetPropNumber(),XCATALOG_GetPropString(),
XCATALOG_GetPropShort(),XCATALOG_GetPropXI64(),
XCATALOG_GetPropLong()
*/
PUBFUNC XSTATUS XCATALOG_GetPropChar(
									 _in_  XCATHANDLE     cat_handle,
									 _in_  XPROGHANDLE prog_handle,
									 _in_  XCATALOG_PROP prop_num,
									 _out_ XUCHAR         *pVal /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a char property for the specified program.
@param[in] cat_handle    The handle for the catalog. {HANDLE}
@param[in] prog_handle   The handle for the program.
@param[in] prop_num      The property to get.
@param[out] pVal         The value of the given property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see  	XCATALOG_SetPropChar(), XCATALOG_GetPropBool(),XCATALOG_GetPropData(),
XCATALOG_GetPropNumber(),XCATALOG_GetPropString(),
XCATALOG_GetPropShort(),XCATALOG_GetPropXI64(),
XCATALOG_GetPropLong()
*/
PUBFUNC XSTATUS XCATALOG_GetPropU8(
									 _in_  XCATHANDLE     cat_handle,
									 _in_  XPROGHANDLE prog_handle,
									 _in_  XCATALOG_PROP prop_num,
									 _out_ uint8_t         *pVal /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a char property for the specified program.
@param[in] cat_handle    The handle for the catalog. {HANDLE}
@param[in] prog_handle   The handle for the program.
@param[in] prop_num      The property to get.
@param[out] pVal         The value of the given property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see  	XCATALOG_SetPropChar(), XCATALOG_GetPropBool(),XCATALOG_GetPropData(),
XCATALOG_GetPropNumber(),XCATALOG_GetPropString(),
XCATALOG_GetPropShort(),XCATALOG_GetPropXI64(),
XCATALOG_GetPropLong()
*/
PUBFUNC XSTATUS XCATALOG_GetPropI8(
									 _in_  XCATHANDLE     cat_handle,
									 _in_  XPROGHANDLE prog_handle,
									 _in_  XCATALOG_PROP prop_num,
									 _out_ int8_t         *pVal /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a short property for the specified program.
@param[in] cat_handle    The handle for the catalog. {HANDLE}
@param[in] prog_handle   The handle for the program.
@param[in] prop_num      The property to get.
@param[out] pVal         The value of the given property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see  	XCATALOG_SetPropShort(), XCATALOG_GetPropBool(),XCATALOG_GetPropData(),
XCATALOG_GetPropNumber(),XCATALOG_GetPropString(),
XCATALOG_GetPropChar(),XCATALOG_GetPropXI64(),
XCATALOG_GetPropLong()
*/
PUBFUNC XSTATUS XCATALOG_GetPropShort(
									  _in_  XCATHANDLE     cat_handle,
									  _in_  XPROGHANDLE prog_handle,
									  _in_  XCATALOG_PROP prop_num,
									  _out_ XUSHORT         *pVal /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a short property for the specified program.
@param[in] cat_handle    The handle for the catalog. {HANDLE}
@param[in] prog_handle   The handle for the program.
@param[in] prop_num      The property to get.
@param[out] pVal         The value of the given property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see  	XCATALOG_SetPropShort(), XCATALOG_GetPropBool(),XCATALOG_GetPropData(),
XCATALOG_GetPropNumber(),XCATALOG_GetPropString(),
XCATALOG_GetPropChar(),XCATALOG_GetPropXI64(),
XCATALOG_GetPropLong()
*/
PUBFUNC XSTATUS XCATALOG_GetProp32(
									  _in_  XCATHANDLE     cat_handle,
									  _in_  XPROGHANDLE prog_handle,
									  _in_  XCATALOG_PROP prop_num,
									  _out_ uint32_t         *pVal /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a long property for the specified program.
@param[in] cat_handle    The handle for the catalog. {HANDLE}
@param[in] prog_handle   The handle for the program.
@param[in] prop_num      The property to get.
@param[out] pVal         The value of the given property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see  	XCATALOG_SetPropLong(), XCATALOG_GetPropShort(),XCATALOG_GetPropBool(),XCATALOG_GetPropData(),
XCATALOG_GetPropNumber(),XCATALOG_GetPropString(),
XCATALOG_GetPropChar(),XCATALOG_GetPropXI64(),
XCATALOG_GetPropLong()
*/
PUBFUNC XSTATUS XCATALOG_GetPropLong(
									  _in_  XCATHANDLE		cat_handle,
									  _in_  XPROGHANDLE		prog_handle,
									  _in_  XCATALOG_PROP	prop_num,
									  _out_ XULONG			*pVal /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a XI64 property for the specified program.
@param[in] cat_handle    The handle for the catalog. {HANDLE}
@param[in] prog_handle   The handle for the program.
@param[in] prop_num      The property to get.
@param[out] pVal         The value of the given property.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see  	XCATALOG_SetPropXI64(), XCATALOG_GetPropBool(),XCATALOG_GetPropData(),
XCATALOG_GetPropNumber(),XCATALOG_GetPropString(),
XCATALOG_GetPropChar(),XCATALOG_GetPropShort(),
XCATALOG_GetPropLong()
*/
PUBFUNC XSTATUS XCATALOG_GetPropXI64 (
									  _in_ XCATHANDLE cat_handle,
									  _in_ XPROGHANDLE prog_handle,
									  _in_ XCATALOG_PROP prop_num,
									  _out_ XI64 *pVal		/* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Determines if a property has been set for a given program.
    @param[in] cat_handle    The handle for the catalog  {HANDLE}
    @param[in] prog_handle   The handle for the item to be updated
    @param[in] prop_num      The property to check.
    @param[out] pVal         XTRUE if the property has been set.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_IsPropInitialized(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XBOOL          *pVal                                      /* \XRPC OUT */ );
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_prog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Copies properties from one program to another.
    @param[in] cat_handle   The handle for the catalog   {HANDLE}
    @param[in] from_prog_handle  The handle for the item the properties to be copied from
    @param[in] to_prog_handle  The handle for the item the properties to be copied to
    @param[in] options	Copy options
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	@note This function should be used only for the actions specified in the options.

*/
PUBFUNC XSTATUS XCATALOG_CopyProperties(XCATHANDLE cat_handle,
										XPROGHANDLE from_prog_handle,
										XPROGHANDLE to_prog_handle,
										XCATALOG_COPY_PROP_OPTIONS options);
/*==========================================================================*/

/*****************************************************************************/
/* XCATALOG deletion functions */

/*===========================================================================*/
/** @brief Deletes a program from XTV Services. This function
 			removes the catalog entry and deletes the video file.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   The handle for the item to be deleted.
    @return #XSTATUS_OK             Upon successful completion.
    @return #XSTATUS_ASYNCHRONOUS   In case the program is in the midst of a process (e.g. recording) that cannot
  								be stopped immediately,
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_DeleteAll(), #E_XCATALOG_NOTIFY_PROGRAM_DELETED notification

    @note The deletion process may take 2 -3 seconds if the file is very large.
    @note After calling this function, the item in XTV Services stays with a "deleted" status for a very
  		short interval, until it is fully removed.
	@note In case the program is part of an active Review Buffer (RB event), the event and its content remain a part of
 			the review buffer (if required according to the review buffer rules), but it is no longer considered as booked by the user.

*/
PUBFUNC XSTATUS XCATALOG_CommitDeleteItem(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle);
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Deletes all of the programs in the specified catalog.
    @param[in] cat_handle    The handle for the catalog.   {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_CommitDeleteItem()
*/
PUBFUNC XSTATUS XCATALOG_DeleteAll (_in_ XCATHANDLE cat_handle);
/*==========================================================================*/
/*===========================================================================*/
/** @brief Deletes a program from XTV Services. This function only deletes the entry without deleting the file
            Notification to group F_XCLIENT_MSG_GROUP_CATALOG_DELETE and F_XCLIENT_MSG_GROUP_CATALOG_UPDATE
            is cancelled untill all the entries have been changed.The deletion is Synchronous.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   The handle for the item to be deleted.
    @return #XSTATUS_OK             Upon successful completion.

    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_DeleteAll(), #E_XCATALOG_NOTIFY_PROGRAM_DELETED notification

*/
PUBFUNC XSTATUS XCATALOG_SyncDeleteAllWithoutNotification (_in_ XCATHANDLE cat_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Register a callback function which will be called before actual deletion
    @param[in] callback callback function requested by client who wants to confirm deletion before actual deletion
	@param[in] cb_name callback function name (for debug purposes, max length: XCATALOG_MAX_HANDLE_DESC_NAME)
	@param[out] cb_handle   The handle for the callback function.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_ContinueDeletion, XCATALOG_CommitDeleteItem, XCATALOG_UnregisterConfirmDeletion
*/
PUBFUNC XSTATUS XCATALOG_RegisterConfirmDeletion(_in_ XCATALOG_CONFIRM_DELETION_FUNCTION  callback,  _in_ const XUCHAR * cb_name   /* \XRPC IN SIZENULL SIZECONST(XCATALOG_MAX_HANDLE_DESC_NAME) */, _out_ DELETE_CONFIRMATION_CB_HANDLE * cb_handle   /* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Unregister a confirm-deletion callback function
    @param[in] cb_handle   The handle for the callback function.
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_ContinueDeletion, XCATALOG_CommitDeleteItem, XCATALOG_RegisterConfirmDeletion
*/
PUBFUNC XSTATUS XCATALOG_UnregisterConfirmDeletion(_in_ DELETE_CONFIRMATION_CB_HANDLE cb_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Called by client that requested E_XCATALOG_CONFIRM_DELETION_STATUS_WAIT before actual deletion of event in order to complete deletion
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
	@param[in] prog_handle   The handle for the program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS XCATALOG_ContinueDeletion(_in_ XCATHANDLE  cat_handle,
							              _in_ XPROGHANDLE prog_handle);
/*===========================================================================*/
/* @} */

/** @addtogroup x37_catalog_data_operations  */
/* @{ */
/*****************************************************************************/
/** XCATALOG disk size functions */
/*!
  @note The sizes returned by these functions depends on the state of the program:
    Recorded          - Actual disk space.
    Booked for record - Estimated disk space.
    Failed to record  - 0.
*/

/*===========================================================================*/
/** @brief Retrieves the percentage of disk space used by the given program.
    @param[in] cat_handle    The handle for the catalog  {HANDLE}
    @param[in] prog_handle   The handle for the program.
    @param[out] pSize        The % size of the program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see   XCATALOG_GetProgramSize(), XCATALOG_GetRealDuration(), #E_XCATALOG_PROP_PROGRAM_SIZE_KB
*/
PUBFUNC XSTATUS XCATALOG_GetProgramSizeInPercentage (
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XUCHAR         *pSize                                         /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the amount of disk space used by the given program.
    @param[in] cat_handle    The handle for the catalog  {HANDLE}
    @param[in] prog_handle   The handle for the program.
    @param[out] pSize        The size of the program (in KB).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see   XCATALOG_GetProgramSizeInPercentage(), XCATALOG_GetRealDuration(), #E_XCATALOG_PROP_PROGRAM_SIZE_KB

    @note For programs that were actually recorded, the size returned is accurate.
 			For currently recording and booked programs, an estimated size is returned.
	@note In case the program is part of an active Review Buffer (RB event), the size returned is an estimation of the content
 			size after the cut and save operation. Estimation is based on event duration, without including  EITs, guard timse,
 			or the priorites of back-to-back events.
*/
PUBFUNC XSTATUS XCATALOG_GetProgramSize (_in_  XCATHANDLE     cat_handle,
                                        _in_  XPROGHANDLE prog_handle,
                                        _out_ XULONG         *pSize               /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the real time recording duration during the recording process.
    @param[in] cat_handle       The handle for the catalog.  {HANDLE}
    @param[in] prog_handle      The handle for the program.
    @param[out] pReal_duration  The real duration of the program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see   XCATALOG_GetProgramSizeInPercentage(), XCATALOG_GetProgramSize(), #E_XCATALOG_PROP_DURATION_REAL

    @note The #E_XCATALOG_PROP_DURATION_REAL property is updated only at
                the end of a recording. Therefore this function is
                the only means for obtaining this information while a recording is in progress.
 	@note In case the event is a part of a file that contains multiple events (e.g. review buffer)
				the total duration of the file that contains the event is returned. The total duration is
				calculated from the time the file started recording.
*/
PUBFUNC XSTATUS XCATALOG_GetRealDuration(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XDURATION      *pReal_duration                                 /* \XRPC OUT */);
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_prog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Returns the number of items in a view where bool property = val (TRUE or FALSE)
    @param[in] cat_handle    	  The handle for the catalog. {HANDLE}
    @param[in] prop				  The xcatalog boolean property
	@param[in] val				  boolean value (true or false)
	@param[out] pNum_items		  num of items that prop=val
    @return #XSTATUS_OK           Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_SumPropBool (
					_in_ 	XCATHANDLE cat_handle,
					_in_    XCATALOG_PROP prop,
					_in_    XBOOL val,
 					_out_ 	XULONG *pNum_items                                 /* \XRPC OUT */ );
/*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the number of PPV items with the same CA Service ID that currently exist in XTV Services.
    @param[in] cat_handle    	   The handle for the catalog. {HANDLE}
    @param[in] prog_handle   	   The handle for the program.
    @param[out] pNum_items		  The pointer to the number of items in XTV Services with the same CA Service ID (including the item in the query).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_GetNumSamePPVItems (
					_in_ 	XCATHANDLE cat_handle,
 					_in_ 	XPROGHANDLE prog_handle,
					_out_ 	XULONG *pNum_items                                 /* \XRPC OUT */ );
/*==========================================================================*/
                                                                                                                                /* \XRPC_OFF */
/*===========================================================================*/
/** @brief Marks a PPV event as a multi-event one, and sets its GMT midnight corrected grace period (NCU only).
    @param[in] cat_handle    	   The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   	   The handle for the PPV program.
    @param[out] corrected_grace_period GMT midnight corrected grace period - in milliseconds.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @note This function is assumed to be called after CATALOG_SetPropData(#E_XCATALOG_PROP_CA_SERV_DATA) is already called.
*/
PUBFUNC XSTATUS XCATALOG_SetMultiEventPPV (XCATHANDLE cat_handle _in_,
										   XPROGHANDLE prog_handle _in_,
										   XDURATION corrected_grace_period _in_);
/*==========================================================================*/
                                                                                                                                /* \XRPC_ON */
/* @} */

/** @addtogroup x37_catalog_data_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Returns whether a recording is currently in guard time.
    @param[in] cat_handle    		    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   		    The handle for the program.
    @param[out] pProgram_guard_time   Guard time status of the program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_GetGuardTimeState (
					_in_ XCATHANDLE cat_handle,
					_in_ XPROGHANDLE prog_handle,
					_out_ XCATALOG_GUARD_TIME *pProgram_guard_time                /* \XRPC OUT */ );
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_prog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Returns the subtotal of disk space occupied by programs in
  				the catalog, starting from the first item in the catalog
  				until the given item.
    @param[in] cat_handle            The handle for the catalog.  {HANDLE}
    @param[in] prog_handle           The handle for the item in which aggregation should stop.
    @param[out] pAggregate_capacity  The subtotal of disk space occupied (in KB).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_GetSubtotalSizeinKB (
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _out_ XULONG        *pAggregate_capacity                              /* \XRPC OUT */ );
/*==========================================================================*/
/* @} */

/** @addtogroup x37_catalog_operations  */
/* @{ */
/*===========================================================================*/
/** @brief Retrieves the free disk space according to options given.
    @param[in] cat_handle     The handle for the catalog.   {HANDLE}
    @param[in] addDeleted     Adds space marked as deleted to the total free space.
    @param[in] removeBooked   Removes space marked as booked from the total free disk space.
    @param[out] pSize         The free disk space (in KB).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_ApproxedFreeDisk (
            _in_  XCATHANDLE cat_handle,
            _in_  XBOOL      addDeleted,
            _in_  XBOOL      removeBooked,
            _out_ XULONG     *pSize                                              /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the copy index of the last event from a list of selected events to be copied to an external device (e.g, VCR).
    @param[in] cat_handle     The handle for the catalog.  {HANDLE}
    @param[out] pLastIndex    The copy index of the last event.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see #E_XSORT_COPY_INDEX, #E_XCATALOG_PROP_COPY_INDEX

 	This value is used to enable the application to assign a value to the next event that the viewer selects to
 	be copied to the device.
*/
PUBFUNC XSTATUS XCATALOG_GetLastCopyIndex (
                _in_  XCATHANDLE cat_handle,
                _out_ XUCHAR     *pLastIndex                                     /* \XRPC OUT */ );
/*==========================================================================*/
                                                                                                            /* \XRPC_OFF */

/*===========================================================================*/
/** @brief Creates files on disk and events in catalog for testing purposes.
    @param[in]    cat_handle       catalog handle   {HANDLE}
    @param[in]    event_prefix   Prefix of event names (only two letters allowed)
             The PSC will add incremental index to each event. e.g. AE1,AE2
    @param[in]    file_prefix   Prefix of filenames(only two letters allowed)
             The PSC will add incremental index to each file. e.g. AF1,AF2
    @param[in,out] num_records   Number of Recording files. Returns the number of actually done.
    @param[in,out] recording_size  Amount of recoding for each file in MB. Returns the last file size.
    @param[in]    quota_type  Where to record - user / system quota. Currently has no affect.
    @param[in]    file_type   fragmented files or normal. @n
             FRAGMENTATION_NORMAL    (XULONG)0 - write the files one after another.  @n
             FRAGMENTATION_REQUIRED  (XULONG)1 - write files intermittently.    @n

    @param[in]    event_status  status of recording (recoded ,part recorded, etc.)
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_CreateTestRecordings(XCATHANDLE cat_handle,
                                              XUCHAR *event_prefix                     /* \XRPC IN OUT */ ,
                                              XUCHAR *file_prefix                      /* \XRPC IN OUT */ ,
                                              XULONG *num_records                      /* \XRPC IN OUT */,
                                              XULONG *recording_size                   /* \XRPC IN OUT */,
                                              XULONG quota_type,
                                              XULONG file_type,
                                              XEVENT_STATUS event_status);
/*==========================================================================*/
/* @} */
                                                                                                            /* \XRPC_ON */

/*****************************************************************************/
/* XCATALOG skip points functions */

/** @addtogroup x37_skip_points  */
/* @{ */
/*===========================================================================*/
/** @brief Retrieves the number of skip points set by the viewer for a specified event.
    @param[in] cat_handle    The handle for the catalog. {HANDLE}
    @param[in] prog_handle   The handle for the item.
    @param[out] pNumPoints   The number of skip points set.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_SkipPointGetNum(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XULONG         *pNumPoints                                   /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the offset in the file in milliseconds of the skip point specified.
    @param[in] cat_handle    The handle for the catalog  {HANDLE}
    @param[in] prog_handle   The handle for the item.
    @param[in] item_index         The index of the skip point.
    @param[out] pDuration    The offset of the skip point in the file
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_SkipPointGet(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XULONG         item_index,
            _out_ XDURATION     *pDuration                                     /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Removes a skip point for the specified program.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   The handle for the item.
    @param[in] item_index         The index of the skip point to remove.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XCATALOG_SkipPointAdd()
*/
PUBFUNC XSTATUS XCATALOG_SkipPointRemove(_in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XULONG         item_index);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Adds a skip point for the specified program.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   The handle for the item.
    @param[in] current       The offset of the skip point.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_SkipPointRemove()
*/
PUBFUNC XSTATUS XCATALOG_SkipPointAdd(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XDURATION      current);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the first skip point whose file offset is more than the given offset.
    @param[in] cat_handle      The handle for the catalog. {HANDLE}
    @param[in] prog_handle     The handle for the item.
    @param[in] current         The current file offset to search from.
    @param[out] pOffset        The offset of the next skip point.
    @param[out] pPoint_index   The index of the above skip point.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_SkipPointGetPrevious()

    Can be used by the EPG for accessing the nearest skip point during playback.
*/
PUBFUNC XSTATUS XCATALOG_SkipPointGetNext(
            _in_ XCATHANDLE      cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XDURATION      current,
            _out_ XDURATION      *pOffset                                         /* \XRPC OUT */ ,
            _out_ XLONG          *pPoint_index                                    /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the last skip point whose file offset is less than the given offset.
    @param[in] cat_handle     The handle for the catalog.  {HANDLE}
    @param[in] prog_handle    The handle for the item.
    @param[in] current        The given offset.
    @param[out] pOffset       The offset of the previous skip point
    @param[out] pPoint_index  The index of this skip point.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_SkipPointGetNext()

    Can be used by the application for accessing the nearest skip point during playback.
*/
PUBFUNC XSTATUS XCATALOG_SkipPointGetPrevious(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XDURATION      current,
            _out_ XDURATION      *pOffset                                         /* \XRPC OUT */ ,
            _out_ XLONG          *pPoint_index                                    /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Checks if the given program is compatible with the present smart card.
    @param[in] cat_handle     The handle for the catalog.  {HANDLE}
    @param[in] prog_handle    The handle for the item.
    @param[out] pResult Result of the compatibility check: XTRUE or XFALSE
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    Can be used by the application for checking if the program is compatible with the present smart card.
    This depends on the  feature XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY. If it is not enabled
    Then the result of the check is always true.
*/
PUBFUNC XSTATUS XCATALOG_IsCACompatible(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XBOOL          *is_compatible                                    /* \XRPC OUT */ );
/*==========================================================================*/
/*===========================================================================*/
/** @brief Find all the programs related to the given file name
    @param[in]	cat_handle Catalog handle in which the programs will be searched
    @param[in]	pFileName File name to search
    @param[out]	pNum_items_found Pointer to number of found programs,
				maximum XCATALOG_MAX_SAME_FILE_NAME_ITEMS
    @param[out]	pProg_handle Pointer to array of found program handles
    @return #XSTATUS_OK  Upon successful completion.
*/
PUBFUNC XSTATUS XCATALOG_FindByFileNameAll (_in_  XCATHANDLE     cat_handle,
											_in_  XUCHAR* pFileName,
											_out_ XULONG            *pNum_items_found,
											_out_ XPROGHANDLE    *pProg_handle);
/*===========================================================================*/
/*===========================================================================*/
/** @brief Adds a new item to the transcode database
    @param[in] cat_handle               The handle for the catalog. {HANDLE}
    @param[out] prog_handle             Pointer to the handle for the new item.
    @param[in] source_progid            program id of the source entry eg,record/download
    @param[in] transcode_profile_id     Profile ID .
    @return #XSTATUS_OK                 Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/

PUBFUNC	XSTATUS XCATALOG_AddTranscodeItem(_in_ XCATHANDLE cat_handle,
                                          _in_ XULONG source_progid,
									      _in_ XULONG transcode_profile_id ,
									      _out_ XPROGHANDLE *prog_handle);
/*===========================================================================*/

/* Extension of XCATALOG_AddTranscodeItem which takes trans-prog id as extra
argument which is generated from DP*/
#ifdef XTVSER_FEATURE_EMD_SUPPORT
PUBFUNC XSTATUS XCATALOG_AddTranscodeItemEx(_in_ XCATHANDLE cat_handle,
                                            _in_ XCATALOG_TRANSCODE_EVENT_PROPERTIES trans_event_prop,
                                            _out_ XPROGHANDLE *prog_handle);

#endif

/*===========================================================================*/
/** @brief Find all the transcode programs related to the given source handle
    @param[in]	cat_handle Catalog handle in which the programs will be searched
    @param[in]	Src_prog_handle -sourec program handle
    @param[out]	pNum_items_found Pointer to number of found programs,
				maximum XCATALOG_MAX_TRANS_PROFILE_IDS
    @param[out]	pProg_handle Pointer to array of transcode program handles
    @return #XSTATUS_OK  Upon successful completion.
*/

PUBFUNC XSTATUS XCATALOG_FindAllTranscodeBookings(
                                        _in_  XCATHANDLE     cat_handle,
                                         _in_  XPROGHANDLE Src_prog_handle,
                                         _out_ int            *pNum_items_found,
                                         _out_ XPROGHANDLE    *pProg_handle  );

PUBFUNC XSTATUS XCATALOG_GetEventLoc (_in_ XCATHANDLE cat_handle ,
                                     _in_ XPROGHANDLE prog_handle ,
                                     _out_ XLOCATOR_EVENT *event_locator );
/* @} */

/*===========================================================================*/
/*===========================================================================*/
/*===========================================================================*/
/*Extented Add API to support the ppvr db*/
/*Takes the program ID as the argument*/
/*===========================================================================*/
#ifdef XTVSER_FEATURE_EMD_SUPPORT
PUBFUNC XSTATUS XCATALOG_AddItemEx(
            _in_  XCATHANDLE        cat_handle,
            _in_  XPROGRAM_ID        prog_ID,
			_out_ XPROGHANDLE    *pProg_handle,
            _in_  XLOCATOR_EVENT    *pEvent_ref,
            _in_  XTIME             *pTime,
            _in_  XDURATION         duration,
            _in_  XBOOKING_STRATEGY strategy);

/* Function that sets or resets the DP synchronisation status */
PUBFUNC XSTATUS CATALOG_SetDPSyncInProgress(XBOOL state);
PUBFUNC XSTATUS XCATALOG_AddManualItemEx (XCATHANDLE cat_handle _in_,
        const XPROGRAM_ID prog_id _in_,
        XPROGHANDLE *prog_handle _out_,
        XLOCATOR_EVENT *event_ref _in_,
        XTIME *c_time _in_ ,
        XDURATION duration _in_,
        XBOOKING_STRATEGY strategy _in_,
        XRECORD_MAN_FREQUENCY Frequency);

XBOOL CATALOG_IsSignUPDelInProgress(void);
PUBFUNC XSTATUS CATALOG_SetSignUpDelInProgress(XBOOL state);

#endif

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
PUBFUNC XSTATUS XCATALOG_SetPTExpirationTime(
                            _in_ XCATHANDLE cat_handle,
                            _in_ XPROGHANDLE prog_handle);
#endif

/*****************************************************************************/
/* Deprecated definitions section */
/* The definitions below are kept in this h file for backwards compatibility */

/** @addtogroup x37_catalog_deprecated */
/* @{ */

#define E_XEVENT_STAT_REMINDER_SHOWN (11) /*!< @brief From #XEVENT_STATUS, a new property #E_XCATALOG_PROP_REMINDER_SHOWN was
											added to allow the XTV Services clients more flexibility
 											in the reminder implementation especially when there is more than one display.
										 	A reminder was displayed for this program. */
#define     E_XEVENT_STAT_LIVE              (12)  /*!< @brief From #XEVENT_STATUS, with the XRCM dummy live events are no longer used.
													The program is a live entry in catalog.*/
#define     E_XFILTER_TUNER E_XFILTER_RESERVED_1 /*!< @brief Filter used for tuner conflicts - set automatically by XTV Services
														when opening a tuner conflict, not needed with new @ref x37_rcm. */
#define     E_XFILTER_DISK E_XFILTER_RESERVED_2  /*!< @brief Filter used for disk conflicts - set automatically by XTV Services
															when opening a disk conflict, not needed with new @ref x37_rcm. */
#define     E_XSORT_TUNER_PRIORITY E_XSORT_RESERVED_1  /*!< @brief Sort by tuner conflict priority rules, not needed with new @ref x37_rcm. */
#define     E_XSORT_DISK_PRIORITY E_XSORT_RESERVED_2  /*!< @brief Sort by disk conflict priority rules, not needed with new @ref x37_rcm. */
#define     E_XSORT_TUNER_RECORDING E_XSORT_RESERVED_5  /*!< @brief sort tuner conflicts, putting current recording first,
																not needed with new @ref x37_rcm. */
#define EXP_DATE_DEFAULT	XCATALOG_EXP_DATE_DEFAULT /*!< @brief The default expiry date = 0 = never expires renamed to #XCATALOG_EXP_DATE_DEFAULT */
#define E_XCATALOG_PROP XCATALOG_PROP  /*!< @brief Enum no longer exist and was replaced by int value. */
#define E_XCATALOG_PROP_LAST XCATALOG_PROP_INTERNAL_START /*!< @brief value of last property was used for the range of internal properties. */

#define 	E_XCATALOG_PROP_CONFLICT_MARKED_DELETE ((XCATALOG_PROP)100) /*!< @brief @generic Program was marked to be deleted in the conflict screen.
												Not needed in @ref x37_rcm environment.
												@prop_type #XBOOL */
#define 	E_XCATALOG_PROP_CONFLICT_MARKED_HIDDEN ((XCATALOG_PROP)101) /*!< @brief @generic Program was marked to be hidden in the conflict screen.
												Not needed in @ref x37_rcm environment.
										  		@prop_type #XBOOL */
#define 	E_XCATALOG_PROP_EVENT_STATUS ((XCATALOG_PROP)15)		/*!< @brief @generic The event's status - record, recording, partial etc... (see #XEVENT_STATUS enum).
											Replaced by a collection of properties:  #E_XCATALOG_PROP_RECORD_BOOKING_STATUS,
											#E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, #E_XCATALOG_PROP_REMINDER_BOOKING_STATUS,
											#E_XCATALOG_PROP_AUTOTUNE_BOOKING_STATUS, #E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,
											#E_XCATALOG_PROP_IS_FAILED.
										  @prop_type numeric, size: #XULONG */

/* @} */

#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_CTLG_H_ */

