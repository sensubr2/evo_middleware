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
 \Purpose: Generic part of XTT037 interface for XTV Services
\*****************************************************************************/

#ifndef _X37_GEN_H_
#define _X37_GEN_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"  /* general type information */
#include "tv_core.h"  /*  The middleware vendor provides tv_core.h to define the structures used for storing private data. */
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/** @addtogroup xtv_general_defs */
/* @{ */
/*****************************************************************************/
/* 37 Version string */
#define VERSION_37 "37 API - 11.0.9"  /*!< @brief 37 version string. Can be used by clients in their "what.com" strings so that integrators can
								verify compatibility. */

/*****************************************************************************/
/* General definitions section */

#define HOUR_PER_DAY    (24)    /*!< @brief   Number of hours per day. */
#define MIN_PER_HOUR    (60)    /*!< @brief   Number of minutes per hour. */
#define SEC_PER_MIN     (60)    /*!< @brief   Number of seconds per minute. */
#define MILI_PER_SEC    (1000)  /*!< @brief   Number of milliseconds per second. */

#define MILI_PER_DAY (MILI_PER_SEC * SEC_PER_MIN * MIN_PER_HOUR * HOUR_PER_DAY) /*!< @brief   Number of milliseconds per day. */
#define MILI_PER_HOUR (MILI_PER_SEC * SEC_PER_MIN * MIN_PER_HOUR)  /*!< @brief   Number of milliseconds per hour. */
#define MILI_PER_MIN (MILI_PER_SEC * SEC_PER_MIN)   /*!< @brief   Number of milliseconds per minute. */

#define SEC_PER_DAY (SEC_PER_MIN * MIN_PER_HOUR * HOUR_PER_DAY) /*!< @brief   Number of seconds per day. */
#define SEC_PER_HOUR (SEC_PER_MIN * MIN_PER_HOUR) /*!< @brief   Number of seconds per hour. */

#define BIT_PER_BYTE (8)   /*!< @brief   Number of bits per byte. */
#define BYTE_PER_KILO_BYTE (1024)  /*!< @brief   Number of bytes per kilobyte. */
#define KILO_BYTE_PER_MEGA (1024)  /*!< @brief   Number of kilobytes per megabyte. */

#define BYTE_PER_MEGA (BYTE_PER_KILO_BYTE * KILO_BYTE_PER_MEGA)   /*!< @brief   Number of bytes per megabyte. */
#define BIT_PER_KILO_BYTE (BIT_PER_BYTE * BYTE_PER_KILO_BYTE)  /*!< @brief   Number of bits per kilobyte. */
#define BIT_PER_MEGA (BIT_PER_BYTE * BYTE_PER_KILO_BYTE * KILO_BYTE_PER_MEGA)  /*!< @brief   Number of bits per megabyte. */

/* @} */

/*****************************************************************************/
/** @addtogroup x37_module_numbers */
/* @{ */

#define _RESERVED_MODULE_1        (1)  /*!< @brief   Reserved for internal component. */
#define _RESERVED_MODULE_2        (2)  /*!< @brief   Reserved for internal component. */
#define _DBOS_MODULE       (3)        /*!< @brief   DB OS wrapper module. */
#define _DBASE_MODULE      (4)        /*!< @brief   database module. */
#define _XINFO_MODULE      (5)        /*!< @brief   xinfo module. */
#define _RESERVED_MODULE_3       (6)  /*!< @brief   Reserved for internal component. */
#define _RESERVED_MODULE_4       (7)  /*!< @brief   Reserved for internal component. */
#define _RESERVED_MODULE_5       (8)  /*!< @brief   Reserved for internal component. */
#define _RESERVED_MODULE_6       (9)  /*!< @brief   Reserved for internal component. */
#define _RESERVED_MODULE_7       (11)  /*!< @brief   Reserved for internal component. */
#define _PVR_MODULE       (12)         /*!< @brief   PVR module. */
#define _XSETUP_MODULE     (13)       /*!< @brief   XSETUP module. */
#define _XCATALOG_MODULE   (15)       /*!< @brief   XCATALOG module. */
#define _XRCM_MODULE			(17)   /*!< @brief   XRCM module. */
#define _RESERVED_MODULE_8  (18)        /*!< @brief   Reserved for internal component. */
#define _RESERVED_MODULE_9       (19)   /*!< @brief   Reserved for internal component. */
#define _RESERVED_MODULE_10       (20)  /*!< @brief   Reserved for internal component. */
#define _XRIPC_MODULE			(21)    /*!< @brief   XRIPC module. */
#define _XRIPC_BRIDGE_MODULE		(22)  /*!< @brief   XRIPC_BRIDGE module. */
#define _RESERVED_MODULE_11       (24)   /*!< @brief   Reserved for internal component. */
#define _XCLIENT_MODULE (25)             /*!< @brief   XCLIENT module. */
#define _XQUOTA_MODULE		(26)         /*!< @brief   XQUOTA module. */
#define _CACONVERT_MODULE	(27)         /*!< @brief   CACONVERT module. */
#define _RESERVED_MODULE_12       (28)   /*!< @brief   Reserved for internal component. */
#define _RESERVED_MODULE_13       (29)   /*!< @brief   Reserved for internal component. */
#define _RESERVED_MODULE_14       (30)   /*!< @brief   Reserved for internal component. */
#define _XKEYWORDS_MODULE (31)           /*!< @brief   XKEYWORDS module. */
#define _RESERVED_MODULE_15       (37)   /*!< @brief   Reserved for internal component. */
#define _RESERVED_MODULE_16       (45)  /*!< @brief   Reserved for internal component. */
#define _RESERVED_MODULE_17       (47)   /*!< @brief   Reserved for internal component. */
#define _RESERVED_MODULE_18       (48)   /*!< @brief   Reserved for internal component. */
#define _RESERVED_MODULE_19       (49)   /*!< @brief   Reserved for internal component. */
#define _RESERVED_MODULE_20       (101)  /*!< @brief   Reserved for internal component. */
/* @} */



/*****************************************************************************/
/** @addtogroup xtv_error_codes */
/* @{ */
/* values up to 20 are reserved for general errors in xtvtypes.h */

#define XSTATUS_SKIP_POINT_ERROR      ((XSTATUS)20)   /*!< @brief The function failed because of skip point related error. */
#define XSTATUS_NO_SUCH_PROG          ((XSTATUS)21)   /*!< @brief The function failed because a DB entry was missing. */
#define XSTATUS_NO_NEW_REC            ((XSTATUS)22)   /*!< @brief The function failed because there wasn't a new entry available in a data structure. */
#define XSTATUS_NO_MATCH              ((XSTATUS)23)   /*!< @brief The search function failed because it couldn't find a match as required. */
#define XSTATUS_RECS_FAIL             ((XSTATUS)24)   /*!< @brief The function failed because there was no such record in the DB */
#define XSTATUS_HANDLE_FAIL           ((XSTATUS)25)   /*!< @brief The function failed because of handle related problems. */
#define XSTATUS_NO_SKIP_POINT         ((XSTATUS)26)   /*!< @brief The function failed because it couldn't find a skip point. */
#define XSTATUS_EVENT_FAIL            ((XSTATUS)27)   /*!< @brief The function failed because of problem in event params. */
#define XSTATUS_CONNECTION_IS_USED    ((XSTATUS)28) /*!< @brief The function failed because it attempts to use a connection path which is currently used*/
#define XSTATUS_CONNECTION_ISNT_USED  ((XSTATUS)29) /*!< @brief The function failed because it attempts to use a connection which is invalid. */

#define XSTATUS_PROGRAM_EXIST         ((XSTATUS)30) /*!< @brief The function failed because the program already exists in the catalog. */
#define XSTATUS_PROGRAM_CANNOT_PLAY   ((XSTATUS)31) /*!< @brief The function failed because it is not possible to play back the program*/
#define XSTATUS_CANT_DEL              ((XSTATUS)32) /*!< @brief The function failed because it cannot perform deletion. */
#define XSTATUS_CANT_SET_PROP         ((XSTATUS)33) /*!< @brief The function failed because the property cannot be set*/
#define XSTATUS_WAIT_STOP_RECORD      ((XSTATUS)34) /*!< @brief The function failed because it cannot delete until recording stops*/
#define XSTATUS_WAIT_STOP_PLAY        ((XSTATUS)35) /*!< @brief The function failed because it cannot delete until playback stops*/
#define XSTATUS_NULL_POINTER          ((XSTATUS)36) /*!< @brief The function failed because an unexpected null pointer was given as a patameter. */
#define XSTATUS_XTV_NOT_ENTITLED      ((XSTATUS)37) /*!< @brief The function failed because the viewer is not entitled to use XTV Services*/
#define XSTATUS_WAIT_STOP_CONVERSION  ((XSTATUS)38) /*!< @brief The function failed because it cannot delete until PECM conversion stops*/
#define XSTATUS_DISK_FAIL             ((XSTATUS)39) /*!< @brief The function failed because of disk failurs. */

#define XSTATUS_INVALID_PARAMS        ((XSTATUS)41) /*!< @brief The function failed because it was given invalid parameters*/
#define XSTATUS_INVALID_HANDLE        ((XSTATUS)42) /*!< @brief The function failed because it was given an invalid handle*/
#define XSTATUS_OVER_SIZE             ((XSTATUS)45) /*!< @brief The function failed because it overflowed a maximum limit. */
#define XSTATUS_IN_TRANSITION         ((XSTATUS)46) /*!< @brief The function failed because it accessed an entity in transition. */
#define XSTATUS_DOWN_SIZE			  ((XSTATUS)47) /*!< @brief The function failed because it underflowed a minimum limit. */
#define XSTATUS_NOT_SUPPORTED         ((XSTATUS)48) /*!< @brief The function failed because the feature requested is not supported in this project. */
#define XSTATUS_OK_NO_SUCH_JOB 		  ((XSTATUS)49)	/*!< @brief   The function failed because the requested job could not be found. */

#define XSTATUS_NO_SUCH_INDEX         ((XSTATUS)51) /*!< @brief The function failed because it was accessing an index which is out of bounds*/
#define XSTATUS_NO_SEMAPHORE          ((XSTATUS)52) /*!< @brief The function failed because it failed to create a semaphore. */
#define XSTATUS_LIST_FULL             ((XSTATUS)53) /*!< @brief The function failed because it attempts inserting an object to a full list. */
#define XSTATUS_SENT_MSG_FAILED       ((XSTATUS)55) /*!< @brief The function failed because it failed sending message*/
#define XSTATUS_TUNER_CONFLICT  	  ((XSTATUS)56)      /*!< @brief   The request cannot be handled, due to lack of available tuners. */
#define XSTATUS_OK_TUNER_CHANGED 	  ((XSTATUS)57)     /*!< @brief   The live viewing has switched tuners due to a live viewing request for the
														same service as the current live viewing with different strategy.  */
#define XSTATUS_OK_NO_RETUNE     	  ((XSTATUS)58)     /*!< @brief   A live viewing request with the action #F_XPVR_LIVE_TUNER_NO_RETUNE can be
														executed using the current live viewing tuner. */
#define XSTATUS_OK_TUNER_DEFERRED     ((XSTATUS)59)  /*!< @brief   A live viewing request with the strategy #F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE
														could not be executed immediately due to lack of available tuners. The request
												 		remains in a "waiting" state until it can be fulfilled. */

#define XSTATUS_TIME_NOT_AVAILABLE      ((XSTATUS)61) /*!< @brief The function failed because it is accessing a time related
														information when time is not available in the system. */
#define XSTATUS_TUNE_INFO_NOT_AVAILABLE ((XSTATUS)62) /*!< @brief The function failed because it is accessing an over-the-air related
														information when such information is not available in the system. */

#define XSTATUS_PROP_UNINIT  			((XSTATUS)70)  /*!< @brief The function failed because it attempted to access an uninitialized property. */

#define XSTATUS_PROGRAM_CANT_PLAY   ((XSTATUS)80)   /*!< @brief The function failed because the entity it referred to cannot be played. */
#define XSTATUS_PROGRAM_CANT_RECORD ((XSTATUS)81)   /*!< @brief The function failed because the entity, it refers to cannot be recorded. */

#define XSTATUS_OUT_OF_RANGE		((XSTATUS)90)   /*!< @brief The function failed because it was referring to a value that is out of range. */
#define XSTATUS_BAD_CLIENT			((XSTATUS)91)   /*!< @brief The function failed because it was referring to a non-existing client id. */
#define XSTATUS_IS_OPENED			((XSTATUS)92)   /*!< @brief The function failed because it opened an entity already opened. */
#define XSTATUS_IS_CLOSED			((XSTATUS)93)   /*!< @brief The function failed because it opened an closed entity which should be opened. */
#define XSTATUS_UNSUPPORTED_STREAM_TYPE    ((XSTATUS)94) /*!< @brief The function failed because it requested an action related to
															a stream type not supported by the STB. */
#define XSTATUS_PVR_NOT_ENABLED		((XSTATUS)96) /*!< @brief The function failed because it requested a PVR functionality not available at the moment. */
#define XSTATUS_RELEASING_RESOURCES ((XSTATUS)97) /* !< @brief The function failed because the relevant jobs acquired resources that are pending release */
#define XSTATUS_RB_FILE_IN_USE  ((XSTATUS)98)  /*!< @brief The function failed because it accessed a RB file which is in use.  */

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

/*****************************************************************************/
/** @addtogroup x37_module_error_values */
/* @{ */
/* Module-specific error codes section */

/* XDB error codes */
#define DB_ERR_HANDLE_FAIL            X_ERR_CREATE(_DBASE_MODULE,XSTATUS_HANDLE_FAIL,"")  /*!< @brief The DB function failed because
																								there were not enough handles available. */
#define DB_ERR_NO_REC                 X_ERR_CREATE(_DBASE_MODULE,XSTATUS_RECS_FAIL,"")  /*!< @brief The DB function failed because
																		it was given a handle which doesn't refer to an existing DB entry. */
#define DB_WARN_NO_MATCH              X_WARN_CREATE(_DBASE_MODULE,XSTATUS_NO_MATCH,"") /*!< No match found in the DB for the search function. */

#define XDB_ERR_GET_SIZE_FAILED       X_ERR_CREATE(_DBASE_MODULE,XSTATUS_FILE_GET_SIZE_FAIL,"") /*!< @brief DB failed to get file size. */
#define XDB_ERR_OPEN_FAILED			  X_ERR_CREATE(_DBASE_MODULE,XSTATUS_FILE_OPEN_FAIL,"")    /*!< @brief DB failed to open file. */
#define XDB_ERR_DELETE_FAILED		  X_ERR_CREATE(_DBASE_MODULE,XSTATUS_FILE_DELETE_FAIL,"")  /*!< @brief DB failed to delete file. */
#define XDB_ERR_RENAME_FAILED		  X_ERR_CREATE(_DBASE_MODULE,XSTATUS_FILE_RENAME_FAIL,"")  /*!< @brief DB failed to rename file. */
#define XDB_ERR_WRITE_FAILED		  X_ERR_CREATE(_DBASE_MODULE,XSTATUS_FILE_WRITE_FAIL,"")  /*!< @brief DB failed to write to file. */
#define XDB_ERR_READ_FAILED			  X_ERR_CREATE(_DBASE_MODULE,XSTATUS_FILE_READ_FAIL,"")   /*!< @brief DB failed to read from file. */
#define XDB_ERR_CLOSE_FAILED		  X_ERR_CREATE(_DBASE_MODULE,XSTATUS_FILE_CLOSE_FAIL,"")  /*!< @brief DB failed to close file. */
#define XDB_ERR_FLUSH_FAILED		  X_ERR_CREATE(_DBASE_MODULE,XSTATUS_FILE_FLUSH_FAIL,"")  /*!< @brief DB failed to flush file. */
#define XDB_ERR_SEEK_FAILED			  X_ERR_CREATE(_DBASE_MODULE,XSTATUS_FILE_SEEK_FAILED,"")  /*!< @brief DB failed to perform seek
																								operation on a file. */

/* XINFO error codes */
#define XINFO_ERR_SKIP_POINT          X_ERR_CREATE(_XINFO_MODULE,XSTATUS_SKIP_POINT_ERROR,"") /*!< @brief The XINFO function failed because
																							 a non-existing skip point index was given. */
#define XINFO_ERR_NO_SUCH_PROG        X_ERR_CREATE(_XINFO_MODULE,XSTATUS_NO_SUCH_PROG,"")  /*!< @brief The XINFO search function failed because
																							it couldn't find a program as requested. */

#define XINFO_WARN_NO_MATCH           X_WARN_CREATE(_XINFO_MODULE,XSTATUS_NO_MATCH,"")  /*!< @brief The XINFO search function failed because
																						it coudln't find a program matching search criteria. */
#define XINFO_WARN_NO_SKIP_POINT      X_WARN_CREATE(_XINFO_MODULE,XSTATUS_NO_SKIP_POINT,"")

/* XCATALOG error codes */
#define XCATALOG_ERR_INVALID_PARAMS        X_ERR_CREATE(_XCATALOG_MODULE,XSTATUS_INVALID_PARAMS,"") /*!< @brief The catalog function failed because
																										of invalid parameters */
#define XCATALOG_ERR_NULL_POINTER          X_ERR_CREATE(_XCATALOG_MODULE,XSTATUS_NULL_POINTER,"") /*!< @brief The catalog function failed because
																										a null pointer was given. */
#define XCATALOG_ERR_DB_FULL               X_ERR_CREATE(_XCATALOG_MODULE,XSTATUS_LIST_FULL,"") /*!< @brief The catalog add item function failed because
																									its database is full */
#define XCATALOG_ERR_CANT_SET_PROP         X_ERR_CREATE(_XCATALOG_MODULE,XSTATUS_CANT_SET_PROP,"") /*!< @brief The catalog function for setting property
																								failed because the property cannot be set */
#define XCATALOG_ERR_PROP_UNINIT           X_ERR_CREATE(_XCATALOG_MODULE,XSTATUS_PROP_UNINIT,"") /*!< @brief The catalog function for retrieving property
																								failed because the property was not initialized */
#define XCATALOG_ERR_PROGRAM_IN_TRANSITION X_ERR_CREATE(_XCATALOG_MODULE,XSTATUS_IN_TRANSITION,"") /*!< @brief  XCATALOG_StartProcess() function failed
																								because the program is already in temp state */

#define XCATALOG_WARN_WAIT_STOP_RECORD      X_WARN_CREATE(_XCATALOG_MODULE,XSTATUS_WAIT_STOP_RECORD,"") /*!< @brief   XCATALOG_CommitDeleteItem() failed
																						because it needs to wait for the program to stop recording*/
#define XCATALOG_WARN_WAIT_STOP_PLAY        X_WARN_CREATE(_XCATALOG_MODULE,XSTATUS_WAIT_STOP_PLAY,"") /*!< @brief   XCATALOG_CommitDeleteItem() failed
																						because it needs  to wait for the program to stop playing*/
#define XCATALOG_WARN_PROGRAM_ALREADY_EXIST X_WARN_CREATE(_XCATALOG_MODULE,XSTATUS_PROGRAM_EXIST,"") /*!< @brief XCATALOG_FinishProcess() was called for
																								a new event that already exists in the catalog. */
#define XCATALOG_WARN_DIDNT_FIND_BY_ID        XINFO_WARN_NO_MATCH  /*!< @brief XCATALOG_FindById() couldn't find the program. */
#define XCATALOG_WARN_DIDNT_FIND_BY_REF			XINFO_WARN_NO_MATCH /*!< @brief The catalog search by locator function couldn't find the program. */
#define XCATALOG_WARN_WAIT_STOP_CONVERSION	X_WARN_CREATE(_XCATALOG_MODULE,XSTATUS_WAIT_STOP_CONVERSION,"")/*!< @brief   XCATALOG_CommitDeleteItem() failed
																								because it needs to wait for the PECM conversion to stop*/
#define XCATALOG_WARN_NOT_SUPPORTED         X_WARN_CREATE(_XCATALOG_MODULE,XSTATUS_NOT_SUPPORTED,"")/*!< @brief The catalog doesn't support
																								this feature in this configuration.*/

/* XSETUP error codes */
#define XSETUP_ERR_INVALID_PARAMS	X_ERR_CREATE(_XSETUP_MODULE,XSTATUS_INVALID_PARAMS,"")  /*!< @brief The setup function failed because
																										of invalid parameters */

/* XCLIENT error codes */
#define XCLIENT_ERR_OUT_OF_RANGE X_ERR_CREATE(_XCLIENT_MODULE,XSTATUS_OUT_OF_RANGE,"")  /*!< @brief The xclient function was called with
																					#XCLIENT_NOTIFY_TYPE out of range. */
#define XCLIENT_ERR_LIST_FULL X_ERR_CREATE(_XCLIENT_MODULE,XSTATUS_LIST_FULL,"")  /*!< @brief XCLIENT_Add() failed because client db is full. */
#define XCLIENT_ERR_BAD_CLIENT X_ERR_CREATE(_XCLIENT_MODULE,XSTATUS_BAD_CLIENT,"")   /*!< @brief The xclient function was called
																						with wrong client handle. */
#define XCLIENT_ERR_NOT_FOUND X_ERR_CREATE(_XCLIENT_MODULE,XSTATUS_NO_MATCH,"") /*!< @brief The xclient search function couldn't find the client. */
#define XCLIENT_ERR_ALREADY_OPENED X_ERR_CREATE(_XCLIENT_MODULE, XSTATUS_IS_OPENED, "") /*!< @brief XCLIENT_Open() was called for
																							a client already opened. */
#define XCLIENT_ERR_IS_CLOSED X_ERR_CREATE(_XCLIENT_MODULE, XSTATUS_IS_CLOSED, "") /*!< @brief An xclient function that requires
																							an open client was called with a closed client. */
#define XCLIENT_ERR_INVALID_PARAM X_ERR_CREATE(_XCLIENT_MODULE,XSTATUS_INVALID_PARAMS, "")  /*!< @brief The xclient function failed because
																										of invalid parameters */

/* XQUOTA error codes */
#define XQUOTA_ERR_INVALID_PARAMS	X_ERR_CREATE(_XQUOTA_MODULE,XSTATUS_INVALID_PARAMS,"")  /*!< @brief The quota function failed because
																										of invalid parameters */
#define XQUOTA_ERR_OVER_SIZE		X_ERR_CREATE(_XQUOTA_MODULE,XSTATUS_OVER_SIZE,"")  /*!< @brief A quota that contains more content
																							than its maximum size was accessed. */
#define XQUOTA_ERR_DOWN_SIZE		X_ERR_CREATE(_XQUOTA_MODULE,XSTATUS_DOWN_SIZE,"")  /*!< @brief An attempt to modify quota size failed
																				because quota contained more content than its new size. */
#define XQUOTA_ERR_OUT_OF_RANGE		X_ERR_CREATE(_XQUOTA_MODULE,XSTATUS_OUT_OF_RANGE,"") /*!< @brief Quota function was called
																								with a quota id out of quota range, */

/* XKEYWORDS error codes */
#define XKEYWORDS_ERR_NO_SUCH_KEYWORD		X_ERR_CREATE(_XKEYWORDS_MODULE,XSTATUS_NO_SUCH_PROG,"") /*!< @brief Keywords function was called
																									with a non-existing keyword. */
#define XKEYWORDS_ERR_KEYWORD_EXISTS		X_ERR_CREATE(_XKEYWORDS_MODULE,XSTATUS_PROGRAM_EXIST,"") /*!< @brief XKEYWORDS_AddKeyword()
																								was called with an existing keyword value. */

/* XPVR error codes */
#define XPVR_ERR_RB_FILE_IN_USE   X_ERR_CREATE(_PVR_MODULE, XSTATUS_RB_FILE_IN_USE, "") /*!< @brief PVR function accessed a RB file which
                                                                                        is in use. */
/* @} */


/*****************************************************************************/
/* XTV Services notifications section */
/** @addtogroup x37_notify_types */
/* @{ */
/** @brief Notification types used for sending notifications to clients of XTV Services. */
typedef enum XNOTIFY_TYPE_ {

    E_XNOTIFY_TYPE_EXTERNAL_FIRST=300, /*!< @brief Start the range of external messages */

	/* pvr notifications */
    E_XPVR_NOTIFY_CREATED_LIVE = 301, /*!< @brief A live connection was created.
									    @id The live xconnection created
									    @payload No additional information
									   	@group #F_XCLIENT_MSG_GROUP_PVR_TUNE*/
    E_XPVR_NOTIFY_START_LIVE = 302, /*!< @brief A live connection started running, or failed to start running.
									    @id The live xconnection started
									    @payload Success or failure reason - from #XRECORD_REASON enum
									   	@group #F_XCLIENT_MSG_GROUP_PVR_TUNE  */
    E_XPVR_NOTIFY_STOP_LIVE = 303, /*!< @brief A live connection stopped running, either upon client request or due to a failure.
									    @id The live xconnection stopped
									    @payload Success or failure reason - from #XRECORD_REASON enum
									   	@group #F_XCLIENT_MSG_GROUP_PVR_TUNE  */
    E_XPVR_NOTIFY_DESTROYED_LIVE = 304, /*!< @brief A live connection was destroyed.
									    @id The live xconnection destroyed
									    @payload No additional information
									   	@group #F_XCLIENT_MSG_GROUP_PVR_TUNE*/
    E_XPVR_NOTIFY_LIVE_SNATCHED = 305 , /*!< @brief A live connection was stopped in favor of a higher priority recording.
									    @id No additional information
									    @payload No additional information
									   	@group #F_XCLIENT_MSG_GROUP_PVR_TUNE*/
    E_XPVR_NOTIFY_END_LIVE = 306,	     /*!< @brief A live connection should be stopped by the client.
									    @id The live xconnection to be stopped
									    @payload Reason for stopping the live xconnection - from #XRECORD_REASON enum
									   	@group #F_XCLIENT_MSG_GROUP_PVR_TUNE*/
   	E_XPVR_NOTIFY_CREATED_RECORD = 310, /*!< @brief A record connection was created.
									    @id The record xconnection created
									    @payload No additional information
									    @group #F_XCLIENT_MSG_GROUP_PVR_RECORD  */
    E_XPVR_NOTIFY_START_RECORD = 311, /*!< @brief A record connection started running, or failed to start running.
									    @id The record xconnection started or failed to start.
									    @payload Success of failure reason - from #XRECORD_REASON enum
									    @group #F_XCLIENT_MSG_GROUP_PVR_RECORD  */
    E_XPVR_NOTIFY_STOP_RECORD = 312, /*!< @brief A record connection stopped running, either upon client request or due to a failure.
									    @id The record xconnection stopped
									    @payload Success of failure reason - from #XRECORD_REASON enum
									    @group #F_XCLIENT_MSG_GROUP_PVR_RECORD    */
    E_XPVR_NOTIFY_DESTROYED_RECORD = 313,    /*!< @brief A record connection was destroyed.
									    @id The record xconnection destroyed
									    @payload No additional information
									    @group #F_XCLIENT_MSG_GROUP_PVR_RECORD  */
    E_XPVR_NOTIFY_CREATED_PLAY = 320,    /*!< @brief A playback connection was created.
									    @id The playback xconnection created
									    @payload No additional information
									    @group #F_XCLIENT_MSG_GROUP_PVR_PLAY  */
    E_XPVR_NOTIFY_START_PLAY = 321,         /*!< @brief A playback connection started running, or failed to start running.
									    @id The playback xconnection started.
									    @payload Success of failure reason - from #XRECORD_REASON enum
									    @group #F_XCLIENT_MSG_GROUP_PVR_PLAY    */
    E_XPVR_NOTIFY_STOP_PLAY = 322, /*!< @brief A playback connection stopped running, either upon client request or due to a failure.
									    @id The playback xconnection stopped
									    @payload Success of failure reason - from #XRECORD_REASON enum
									    @group #F_XCLIENT_MSG_GROUP_PVR_PLAY    */
    E_XPVR_NOTIFY_DESTROYED_PLAY = 323,     /*!< @brief A playback connection was destroyed.
									    @id The playback xconnection destroyed
									    @payload No additional information
									    @group #F_XCLIENT_MSG_GROUP_PVR_PLAY  */
    E_XPVR_NOTIFY_SPEED = 330,        /*!< @brief The playback speed has changed.
									    @id The playback xconnection whose speed has changed
									    @payload #XLONG. The streaming speed of the program streaming on the xconnection.
									    The speed is expressed as a multiple of 1/1000th fractions of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed.
									    @group #F_XCLIENT_MSG_GROUP_PVR_PLAY  */
    E_XPVR_NOTIFY_OFFSET = 331,             /*!< @brief The playback offset has changed.
									    @id The playback xconnection whose offset has changed
									    @payload #XLONG. The offset position from the start of the file, expressed in milliseconds.
									    @group #F_XCLIENT_MSG_GROUP_PVR_PLAY  */
    E_XPVR_NOTIFY_REACHED_BEGIN = 332,      /*!< @brief Playback has reached the beginning of the file.
									    @id The playback xconnection whose beginning was reached
									    @payload No additional information
									    @group #F_XCLIENT_MSG_GROUP_PVR_PLAY  */
    E_XPVR_NOTIFY_REACHED_END = 333,        /*!< @brief Playback has reached the end of the file.
									    @id The playback xconnection whose end was reached
									    @payload No additional information
									    @group #F_XCLIENT_MSG_GROUP_PVR_PLAY  */
    E_XPVR_NOTIFY_REACHED_INTERRUPTION = 334,  /*!< @brief Playback has reached the recording interruption position.
									    @id The playback xconnection whose interruption position was reached
									    @payload The offset position of the interruption, expressed in milliseconds.
									    @group #F_XCLIENT_MSG_GROUP_PVR_PLAY   */
    E_XPVR_NOTIFY_REACHED_NEW_EVENT = 335,     /*!< @brief Playback has reached a new event during review buffer playback.
									    @id The playback xconnection on which the new event position was reached
									    @payload The offset position of the new event.
									    @group #F_XCLIENT_MSG_GROUP_PVR_PLAY   */
	E_XPVR_NOTIFY_REACHED_CONTENT_INFO = 336, /*!< @brief Playback has reached new content information bookmark during playback.
										@id The playback xconnection on which the content information bookmark was reached
										@payload The content information.
										@group #F_XCLIENT_MSG_GROUP_PVR_PLAY */
    E_XPVR_NOTIFY_TUNING_STATE_CHANGED = 340,  /*!< @brief The system tuning connection state has changed.
									    @id Number of tuner whose tuning state changed.
									    @payload New tuning state (from #XPVR_TUNING_STATE enumeration).
									    @group #F_XCLIENT_MSG_GROUP_PVR_GENERAL*/
    E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD = 341, /*!< @brief A review buffer recording has started.
									    @id The review buffer recording connection that has started
									    @payload No additional information
									    @group #F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER  */
    E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD = 342,  /*!< @brief The review buffer recording has stopped.
									    @id The review buffer recording connection that has stopped.
									    @payload No additional information.
									    @group #F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER  */
	E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_SPLIT = 343,  /*!< @brief The part of a review buffer that is currently recording has been split from the part that is being played back.
									    @id The new review buffer recording connection that has started.
									    @payload No additional information.
									    @group #F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER  */
	E_XPVR_NOTIFY_END_REVIEW_BUFFER = 344,   /*!< @brief The review buffer should be stopped by the client.
									    @id The review buffer recording connection that needs to be stopped.
									    @payload No additional information.
									    @group #F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER  */
	E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_CURRENT = 345,  /*!< @brief Current review buffer event has been set to save (NCU only).
									    				@id Review buffer recording connection.
									    				@payload No additional information.
									    				@group #F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER  */
	E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD_CURRENT = 346,  /*!< @brief Current review buffer event has been set to stop saving (NCU only).
									    				@id Review buffer recording connection.
									    				@payload No additional information.
									    				@group #F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER  */
	E_XPVR_NOTIFY_ENABLE = 348,			/*!< @brief The PVR "set enabled" call has completed.
									    @id Not relevant.
									    @payload XFALSE if PVR functionality is not enabled, XTRUE if PVR functionality is enabled.
									    @group #F_XCLIENT_MSG_GROUP_PVR_GENERAL  */
	E_XPVR_NOTIFY_LAST = 349,

	/* conflict notifications */
    E_XCONFLICT_NOTIFY_RESERVED_1 = 350,        /* reserved value   */
    E_XCONFLICT_NOTIFY_RESERVED_2 = 351,             /* reserved value   */

    /* RCM conflict notifications */
	E_XRCM_NOTIFY_CONFLICT_OPENED = 352,	  /*!< @brief A conflict was opened by RCM, and awaits resolution by the client.
											    @id The conflict handle.
											    @payload No additional information.
											   	@group #F_XCLIENT_MSG_GROUP_XRCM_CONFLICT_OCCURRED   */
	E_XRCM_NOTIFY_CONFLICT_RESOLVED = 353,			 /*!< @brief A previously open conflict has been resolved.
											    @id The conflict handle.
											    @payload No additional information.
											   	@group #F_XCLIENT_MSG_GROUP_XRCM_CONFLICT_OCCURRED   */
	E_XRCM_NOTIFY_CONFLICT_UPDATED = 354,			 /*!< @brief A previously open conflict has been updated.
											    @id The conflict handle.
											    @payload No additional information.
											   	@group #F_XCLIENT_MSG_GROUP_XRCM_CONFLICT_OCCURRED   */

/* catalog notifications */
    E_XCATALOG_NOTIFY_PROGRAM_DELETED = 360,    /*!< @brief A program has been deleted from the catalog.
                                                  @id The program that was deleted from the catalog.
                                                  @payload #XBOOL - Whether the program data has been deleted from the
                                                  catalog.
                                                  XFALSE - The deleted program was not deleted yet, and can be accessed.
                                                  via the client's callback function.
                                                  XTRUE - The deleted program no longer exists.
												  @group #F_XCLIENT_MSG_GROUP_CATALOG_DELETE   */
    E_XCATALOG_NOTIFY_PROGRAM_ADDED = 361,            /*!< @brief A program has been added to the catalog
												  	@id The program that was added.
												  	@payload No additional information.
												 	@group #F_XCLIENT_MSG_GROUP_CATALOG_ADD   */
    E_XCATALOG_NOTIFY_PROGRAM_UPDATED = 362,          /*!< @brief A program has been updated in the catalog.
												  	@id The program that was updated in the catalog.
												  	@payload The number of the property that was changed.
												 	@group #F_XCLIENT_MSG_GROUP_CATALOG_UPDATE   */
    E_XCATALOG_NOTIFY_PROGRAM_RECORD_START = 370,  /*!< @brief A program has started recording.
													 @id The program that started recording
												 	 @payload No additional information
									   	 			 @group #F_XCLIENT_MSG_GROUP_CATALOG_RECORD   */
    E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP = 371,         /*!< @brief A program has stopped recording.
													 @id The program that stopped recording.
												 	 @payload No additional information.
									   	 			 @group #F_XCLIENT_MSG_GROUP_CATALOG_RECORD   */
    E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL = 372,         /*!< @brief A program has failed recording.
													 @id The program that failed to record.
												 	 @payload The reason for the failure, taken from #XRECORD_REASON enumeration.
									   	 			  @group #F_XCLIENT_MSG_GROUP_CATALOG_RECORD   */
    E_XCATALOG_NOTIFY_PROGRAM_REMINDER = 380,      /*!< @brief The time has passed the time set for a program reminder.
													 @id The program whose reminder has arrived.
												 	 @payload No additional information
									   	 			 @group #F_XCLIENT_MSG_GROUP_CATALOG_REMINDER  */
    E_XCATALOG_NOTIFY_PROGRAM_AUTOTUNE_START = 381,     /*!< @brief A program has reached the time set to auto-tune
													 @id The program whose autotune time has arrived.
												 	 @payload No additional information
									   	 			 @group #F_XCLIENT_MSG_GROUP_CATALOG_AUTOTUNE  */
    E_XCATALOG_NOTIFY_PROGRAM_AUTOTUNE_STOP = 382,      /*!< @brief A program booked for auto-tune has reached its end time
													 @id The program whose end time has arrived.
												 	 @payload No additional information
									   	 			 @group #F_XCLIENT_MSG_GROUP_CATALOG_AUTOTUNE  */
    /* XSETUP notifications */
	E_XSETUP_NOTIFY_VALUE_CHANGED = 385,		/*!< @brief A setup property has been changed.
													 @id The number of the property that has changed.
												 	 @payload No additional information
									   	 			 @group #F_XCLIENT_MSG_GROUP_XSETUP_EVENTS  */

    /* xpush notifications */
	E_XPUSH_NOTIFY_READY = 387,		/*!< @brief Xpush initialized and is ready for use.
													 @id No additional information.
												 	 @payload No additional information
									   	 			 @group #F_XCLIENT_MSG_GROUP_XPUSH_EVENTS  */

	/* device manager notifications */
	E_XDEVICE_MANAGER_NOTIFY = 390, /*!< @brief The device power state changed.
													 @id Device id
												 	 @payload Device power state
									   	 			 @group #F_XCLIENT_MSG_GROUP_XDEVICEMAN_EVENTS  */

	/*XUTIL notifications */
    E_XUTIL_NOTIFY_DISK_CHECK_RESULT = 395,     /*!< @brief Disk check request has returned.
											    @id byte 0: driveno as passed to XUTIL_DISK_ExecuteTest(), byte 1 - test_id.
											    @payload unsigned_char_val[0] : test ResultCode result,
												 unsigned_char_val[1] : test Interpretation result
											   	@group #F_XCLIENT_MSG_GROUP_XUTIL_EVENTS   */

	/* XCLIENT notifications */
	E_XCLIENT_NOTIFY_CLIENT_ADDED = 400,	/*!< @brief A new client was added to the client database.
											 @id The ID of the new client.
										 	 @payload No additional information
							   	 			 @group #F_XCLIENT_MSG_GROUP_XCLIENT_EVENTS  */
	E_XCLIENT_NOTIFY_CLIENT_DELETING = 401,	/*!< @brief A client is being deleted from the client database. This notification is sent prior to the actual client deletion.
											 @id The ID of the client being deleted.
										 	 @payload No additional information
							   	 			 @group #F_XCLIENT_MSG_GROUP_XCLIENT_EVENTS  */
	E_XCLIENT_NOTIFY_CLIENT_PROPERTY_CHANGED = 402,	/*!< @brief A property of the client has changed.
											 @id The ID of the client that has changed.
										 	 @payload The number of the property that was changed.
							   	 			 @group #F_XCLIENT_MSG_GROUP_XCLIENT_EVENTS  */
	E_XCLIENT_NOTIFY_CLIENT_OPENED = 403,		/*!< @brief A client has been "opened".
											 @id The ID of the client that has been opened.
										 	 @payload No additional information
							   	 			 @group #F_XCLIENT_MSG_GROUP_XCLIENT_EVENTS  */
	E_XCLIENT_NOTIFY_CLIENT_CLOSING = 404,	/*!< @brief An client is now "closing". This notification is sent prior to closing the client.
											 @id The ID of the client that is closing.
										 	 @payload No additional information
							   	 			 @group #F_XCLIENT_MSG_GROUP_XCLIENT_EVENTS  */

	/* Reserved range for OCP-EPG notifications. !!! numbers are not to be changed without confirmation of all relevant
	 epg and ocp teams. Range definition is not part of 37 doc, so it doesn't go into Doxygen. */
	E_OCP_NOTIFY_RESERVED_RANGE_START = 480,
	E_OCP_NOTIFY_RESERVED_RANGE_END = 499,

	/* NOTE: When adding new notifications, it is necessary to coordinate with EPG to avoid conflict of message types. */
	E_XNOTIFY_TYPE_EXTERNAL_LAST = 0x3FFF  /* End of the XTV external messages range */
} XNOTIFY_TYPE;


/** @brief notification payload */
typedef struct XNOTIFY_PAYLOAD_ {
    XULONG identifier;  /*!< @brief Identifier for the message */
    XULONG reason;      /*!< @brief A value from the #XNOTIFY_TYPE enumeration */

	 /** @brief extra parameter - depends on the message type */
	union NOTIFY_RESULT {
        XCHAR  signed_char_val[4];  /*!< @brief 4 1-byte signed data */
        XUCHAR unsigned_char_val[4]; /*!< @brief 4 1-byte unsigned data */
        XSHORT  signed_short_val[2];  /*!< @brief 2 2-bytes signed data */
        XUSHORT unsigned_short_val[2]; /*!< @brief 2 2-bytes unsigned data */
        XLONG   signed_val;   /*!< @brief 4-bytes signed data */
        XULONG  unsigned_val; /*!< @brief 4-bytes unsigned data*/
    } result;
} XNOTIFY_PAYLOAD;

/* @} */
/*****************************************************************************/
/** @addtogroup x37_catalog_data_operations  */
/* @{ */
/** @brief Recording reason codes
 @note ERR reason means the recording was stopped, WARN means that the recording will try to continue recording.*/

typedef enum XRECORD_REASON_ {
    E_XREC_ERR_REASON_OK                        =0, /*!< @brief No problems were encountered with the recording */
	E_XREC_ERR_REASON_REQUESTED					=1,	/*!< @brief When the viewer stops recording during the recording process.*/
	E_XREC_ERR_REASON_RESTARTED =2, /*!< @brief Recording restarted after recording toggle, i.e. a recording of an event started, stopped, and restarted. */
	E_XREC_ERR_REASON_TIME_PASSED				=3,	/*!< @brief STB was off when the program was broadcast (i.e., the start time in the
													  database is in the past, or the booked program ended before the PSC attempted to
													  start recording the program).*/
	E_XREC_ERR_REASON_NO_DISK					=4,	/*!< @brief No disk space available.*/
	E_XREC_ERR_REASON_RESERVED_1 =5, /* reserved value*/
	E_XREC_ERR_REASON_RECORD_NEVER_ENDED			=6,	/*!< @brief Power off or crash in midst of recording. */
	E_XREC_ERR_REASON_RESERVED_2 =7, /* reserved value*/
	E_XREC_ERR_REASON_RESERVED_3 = 8, /* reserved value*/
	E_XREC_ERR_REASON_TIMEOUT					=9,	/*!< @brief Notifications from the TV Core never arrived to stop a recording.*/
	E_XREC_ERR_REASON_TUNER_NOT_RELEASED			=10,/*!< @brief Failed to release the tuner during retry. This failure causes the recording
														  not to start as expected. */
	E_XREC_ERR_REASON_RESERVED_4 =11, /* reserved value*/
	E_XREC_ERR_UNREALIZE_FAIL					=12, /*!< @brief Failed to unrealize the previously used hardware path. */
	E_XREC_ERR_REALIZE_FAIL						=13,  /*!< @brief Pipe realize failure (OpenTV returned error). */
	E_XREC_ERR_SVL_FAIL							=14,  /*!< @brief Failed to retrieve SVL handle (OpenTV returned error). */
	E_XREC_ERR_SVL_INDEX_FAIL					=15,  /*!< @brief Failed to retrieve SVL index using channel key (OpenTV returned error). */
	E_XREC_ERR_CURRENT_EVENT_IS_LATER			=16,/*!< @brief The currently broadcast program is scheduled after the program that was
													  requested to record. Therefore the program that was requested to record was missed. */
	E_XREC_WARN_REASON_CA_NORUN = 17, /*!< @brief The content could not be run due to CA error */
	E_XREC_WARN_REASON_CA_STOPPED = 18, /*!< @brief The content was stopped due to CA error */
	E_XREC_ERR_REASON_FILE_ERROR = 19, /*!< @brief The recorded file was faulty */
	E_XREC_WARN_REASON_WRONG_TIMING				=20,/*!< @brief Recording was booked after the scheduled start time, i.e. the viewer booked a current event.*/
	E_XREC_WARN_REASON_TUNE_FAILED				=21, /*!< @brief Failed to tune due to "no signal" from the TV Core. */
	E_XREC_WARN_REASON_SERVICE_FAILED			=22,   /*!< @brief Failed to retrieve SDT handle (OpenTV returned error). */
	E_XREC_ERR_REASON_MW_SHUTDOWN                    =23,	   /* !< @brief Failed because of XTV Shutdown */
	E_XREC_WARN_REASON_RECORD_FAILED				=24,    /*!< @brief Streaming on an xconnection has stopped due to an unknown reason. */
	E_XREC_WARN_REASON_PROGRAM_FAILED			=25,       /*!< @brief Failed to tune for reason other than "no signal" from the TV Core. */
	E_XREC_WARN_REASON_STREAM_FAILED				=26,   /*!< @brief Failed to retrieve one of the essential streams. */
	E_XREC_WARN_REASON_CONFLICT_USER_REQUEST = 27,	/*!< @brief The user requested to cancel this program through an interactive conflict session. */
	E_XREC_WARN_REASON_RECORD_STOPPED			=28,/*!< @brief Recording was stopped unexpectedly by the TV Core, and no other reason is supplied. */
	E_XREC_WARN_REASON_CA_NEED_CARD				=29,  /*!< @brief The card was not inserted in the STB when starting to record.  */
	E_XREC_WARN_REASON_CA_NO_ALLOW				=30,  /*!< @brief The XTV subscription was not set in the card when starting to record. */
	E_XREC_WARN_REASON_CA_UNKNOWN				=31, /*!< @brief An unknown conditional access error occurred. */
	E_XREC_ERR_REASON_SYSTEM_SIGNAL_LOSS =32, /*!< @brief Loss of signal due to an intentional "take-over" by the system (e.g. PIP acquisition in DTV).*/
	E_XREC_WARN_REASON_CONFLICT =33, /*!< @brief Conflicts with other programs (e.g. linked program).*/
	E_XREC_WARN_REASON_CONFLICT_SCHEDULE_CHANGE	=34,/*!< @brief Conflicts with another program due to schedule changes.*/
	E_XREC_WARN_REASON_SERVICE_NON_AVAILABLE =35, /*!< @brief Service unknown*/
	E_XREC_ERR_FILE_LOST =36, /*!< @brief The file was not found during the cleanup process at boot time. */
	E_XREC_ERR_FILE_CHOP =37, /*!< @brief The chop & save action failed for this program. */
	E_XREC_ERR_REASON_UNSUPPORTED_STREAM_TYPE = 38, /*!< @brief The program is broadcast using a streaming type that is not supported by the STB (e.g. HD channels on a non-HD STB).  */
	E_XREC_ERR_REASON_DISK_CHECK = 39,	/*!< @brief The recording was stopped due to a disk test asked by the viewer */
	E_XREC_ERR_REASON_UNKNOWN =40, /*!< @brief unknown error reason */
	E_XREC_WARN_REASON_UNKNOWN = 41, /*!< @brief unknown warning reason */
    E_XREC_WARN_REASON_WRONG_TIER_TABLE = 42, /*!< @brief There was no valid tier table in the STB at the event record time (DLA only). */
	E_XREC_WARN_REASON_CA_NO_PERMISSIONS = 43, /*!< @brief FECM Available but not authorized; No purchase options from FECM bundle */
	E_XREC_ERR_REASON_WRONG_CONTENT_GROUP = 44, /*!< @brief The event is not part of its signup group any more */
	E_XREC_ERR_REASON_DISAPPEARED = 45, /*!< @brief The event has been marked as disappeared */
    E_XREC_ERR_VOD_SESSION_EXPIRED = 46,        /*!< @brief The session is expired.*/
    E_XREC_ERR_VOD_INTERNAL_SERVER_ERROR = 47,  /*!< @brief SRM or VOD server experienced an internal error.*/
    E_XREC_ERR_VOD_SERVER_SHUT_DOWN = 48,       /*!< @brief SRM or VOD server has shut down.*/
    E_XREC_ERR_VOD_CLOSE_BY_SERVER = 49,        /*!< @brief SRM server terminated the session.*/
    E_XREC_ERR_VOD_SERVER_RESOURCES_UNAVAILABLE = 50, /*!< @brief SRM server indicated a resource problem.*/
    E_XREC_ERR_VOD_CONTENT_ERROR = 51,          /*!< @brief VOD server indicate an error in while reading the content.*/
    E_XREC_ERR_VOD_TICKET_EXPIRED = 52,         /*!< @brief SRM server indicated that the client is not authorized (anymore) to view the content.*/
    E_XREC_ERR_VOD_SRM_NOT_RESPONDING = 53,     /*!< @brief Three consecutives heart-beats missed by the SRM reconnection failed.*/
    E_XREC_ERR_VOD_NOT_RESPONDING = 54,         /*!< @brief Three consecutives heart-beats havebeen missed by the VOD server and reconnection failed.*/
    E_XREC_ERR_VOD_NO_STREAM = 55,              /*!< @brief In non-pause mode, no UDP packets have been received by the VOD server in the last 2 seconds.*/
    E_XREC_ERR_VOD_CARRIER_FAILED = 56                 /*!< @brief The physical Ethernet connection is lost.*/

} XRECORD_REASON;
/* @} */

/*****************************************************************************/
/* XCATALOG definitions section */
/** @addtogroup x37_catalog_operations */
/* @{ */

/** @brief catalog handle
*/
typedef void    *XCATHANDLE;

#define XCATHANDLE_ILLEGAL       ((XCATHANDLE) 0) /*!< @brief illegal catalog handle value */
 /* @} */


/** @addtogroup x37_catalog_prog_operations  */
/* @{ */

/** @brief catalog program handle */
typedef XUSHORT     XPROGHANDLE;

#define XPROGHANDLE_ILLEGAL     ((XPROGHANDLE) 0xFFFFFFFF)  /*!< @brief illegal program handle value */

/** @brief catalog program ID */
typedef XULONG      XPROGRAM_ID;

#define XPROGRAM_ID_ILLEGAL     (0)  /*!< @brief illegal program ID value */
/* @} */

/** @addtogroup x37_catalog_operations  */
/* @{ */
#define XCATALOG_MAX_SIZE   (1000)    /*!< @brief maximum number of programs in a catalog */
/* @} */

/** @addtogroup x37_catalog_search_operations  */
/* @{ */
#define XCATALOG_MAX_SAME_REF_ITEMS	8 /*!< @brief Max allowed items of the same event reference */

#define XCATALOG_MAX_SAME_IPVOD_LOC_ITEMS 1 /*!< @brief Max allowed items of the same IPVOD locator */

#define XCATALOG_MAX_SAME_DEST_RECORDINGS	8 /*!< @brief Maximum number of allowed foreground recordings for the same destination. */
/* @} */

/** @addtogroup x37_catalog_data_operations  */
/* @{ */
#define XCATALOG_REASON_TEXT_LIVE_STRING	"LIVE" /*!< @brief String representing the live job in the #E_XCATALOG_PROP_REASON_TEXT property string. */

#define XCATALOG_REASON_TEXT_SEPARATOR	"^" /*!< @brief String representing the separator in the #E_XCATALOG_PROP_REASON_TEXT property string. */
/* @} */

/** @addtogroup x37_catalog_operations  */
/* @{ */
/** @brief database properties types */
typedef enum XPROP_TYPE_ {
	E_XPROP_TYPE_UNDEF = 0,
    E_XPROP_TYPE_ULONG,      /*!< @brief unsigned long (4 bytes) */
    E_XPROP_TYPE_LONG,       /*!< @brief signed long (4 bytes) */
    E_XPROP_TYPE_USHORT,     /*!< @brief unsigned short (2 bytes) */
    E_XPROP_TYPE_SHORT,      /*!< @brief signed short (2 bytes) */
    E_XPROP_TYPE_UCHAR,      /*!< @brief unsigned char (1 byte) */
    E_XPROP_TYPE_CHAR,       /*!< @brief signed char (1 byte) */
    E_XPROP_TYPE_STRING,     /*!< @brief null-terminated string */
    E_XPROP_TYPE_BOOLEAN     /*!< @brief Boolean property */
} XPROP_TYPE;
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
#define 	E_XCATALOG_PROP_START_TIME_EXTENDED ((XCATALOG_PROP)7)	/*!< @brief @generic Start time including start record extension
										 			@prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_DURATION_EXTENDED ((XCATALOG_PROP)8)		/*!< @brief @generic Duration including start and end record extensions
										 			@prop_type numeric, size: #XULONG */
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

#define 	E_XCATALOG_PROP_EVENT_STATUS ((XCATALOG_PROP)15)		/*!< @brief @generic The event's status - record, recording, partial etc... (see #XEVENT_STATUS enum).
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
										  		@prop_type data, max size = #MW_PURCHASE_PACKET_MAX_LEN */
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
#define 	E_XCATALOG_PROP_SAVE_FROM_RB_EXTENT ((XCATALOG_PROP)63) /*!< @brief  @generic The status of the part of the event that will be saved from RB (see
										  		#XCATALOG_SAVE_FROM_RB_EXTENT enum).
										  		@prop_type  numeric, size: #XUCHAR */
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

#define XCATALOG_CONFIG_USE_BITMASK_PROPS /* Use bitmasks instead of Boolean properties */
#ifdef XCATALOG_CONFIG_USE_BITMASK_PROPS
#define 	E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY ((XCATALOG_PROP)78)
#define 	E_XCATALOG_PROP_BOOKING_STRATEGY_TEMPORARY ((XCATALOG_PROP)79)
#define 	E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY ((XCATALOG_PROP)80)
#endif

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
#define 	E_XCATALOG_PROP_LOCATOR_IPVOD ((XCATALOG_PROP)97)			/*!< @brief @generic The IPVOD locator
										(reference to the asset within the IPVOD server)
										@prop_type #XDATA, max size = sizeof(#XLOCATOR_IP_VOD) */

#define 	E_XCATALOG_PROP_IS_IPVOD_ASSET ((XCATALOG_PROP)98)		/*!< @brief @generic Whether the program is an IPVOD asset
										@prop_type #XBOOL */

#define 	E_XCATALOG_PROP_OVERRIDE_DELETION_DATE ((XCATALOG_PROP)99)   /* @generic Override deletion date - explicit date when the content should be deleted (ANSI time format)
												Currently implemented only for DirecTV project, for other project returns defual value
										  		@prop_type numeric, size: #XULONG */

	/* support for backwards compatibility */
#ifdef XTVSER_CONFIG_37_BACKWARDS_COMPATIBILITY

#define 	E_XCATALOG_PROP_CONFLICT_MARKED_DELETE ((XCATALOG_PROP)100) /*!< @brief @generic Program was marked to be deleted in the conflict screen.
										  		@prop_type #XBOOL */
#define 	E_XCATALOG_PROP_CONFLICT_MARKED_HIDDEN ((XCATALOG_PROP)101) /*!< @brief @generic Program was marked to be hidden in the conflict screen.
										  		@prop_type #XBOOL */
#endif /* XTVSER_CONFIG_37_BACKWARDS_COMPATIBILITY */

#define 	E_XCATALOG_PROP_ACTION_ON_FINISH_PROCESS_FALSE ((XCATALOG_PROP)102) /*!< @brief @generic Whether an action has to be done on the event when finishing process false.
															will be removed as soon as we get another fix.
													@prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_IS_EPG_VIEWED ((XCATALOG_PROP)103)  /*!< @brief @generic Whether event is considered viewed by EPG.
												@prop_type #XBOOL*/

#define     E_XCATALOG_PROP_GROUP_PROGRAM_ID ((XCATALOG_PROP)104)/*!< @brief @generic The #E_XCATALOG_PROP_PROGRAM_ID value of the event
										  which is the group root.
										@prop_type #XULONG*/

#define 	E_XCATALOG_PROP_BOOKING_TIME ((XCATALOG_PROP)105)/*!< @brief @generic Time of booking event into XCATALOG
										 which is the group root.
										@prop_type #XULONG*/
#define     E_XCATALOG_PROP_IPVOD_EXPIRY_DATE  ((XCATALOG_PROP)106) /*!< @brief @generic IPVOD expiry date of the event.
											@prop_type #XULONG*/

#define XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START 150  /*!< @brief begining of range for project specifc properties */

#define XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_END 199 /*!< @brief end of range for project specifc properties */

#define XCATALOG_PROP_INTERNAL_START 200 /*!< @brief start of range for internal properties */

#define XCATALOG_PROP_INTERNAL_END 255 /*!< @brief end of range for internal properties */

/* @} */


/** @addtogroup x37_catalog_data_operations  */
/* @{ */

/*****************************************************************************/
/* various catalog properties sizes */

#define XFILE_NAME_MAX_LEN      (8) /*!< @brief catalog file name length */

#define XCA_SERV_DATA_MAX_LEN       (16) /*!< @brief max length for #E_XCATALOG_PROP_CA_SERV_DATA property */

#define XCATALOG_REASON_TEXT_MAX_LEN    ((MW_MAX_EVENT_NAME * 2)+2)   /*!< @brief max length for #E_XCATALOG_PROP_REASON_TEXT property */

#define  XCATALOG_COPY_INDEX_DEFAULT (0) /*!< @brief default value for the #E_XCATALOG_PROP_COPY_INDEX property */

#define XCATALOG_EXP_DATE_DEFAULT 	(0) /*!< @brief the default expiry date = 0 = never expires */

#define XCATALOG_PLANNER_VISIBILITY_TIME_DEFAULT        (0)			/*!< @brief default visibility time, for property #E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME */

#define XCATALOG_PLANNER_VISIBILITY_TIME_MAX           (0xFFFFFFF)	/*!< @brief event is never visible in the play planner screens (In DTV only applies for #F_XBOOKING_TYPE_PUSH events), relevant for property #E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME */

/*****************************************************************************/
/** @brief Values describing the status of an event that was scheduled for a recording and/or a reminder.
 They are used for the #E_XCATALOG_PROP_EVENT_STATUS property */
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
	E_XEVENT_STAT_LAST	 /* dummy - last enum value */
} XEVENT_STATUS;

/*****************************************************************************/
/* These values describe the possible planner visibility types for #E_XCATALOG_PROP_PLANNER_FLAGS property*/
#define F_XPLANNER_FLAGS_SHOWINGS (0x01)     /*!< @brief Show in "Play Showings" */
#define F_XPLANNER_FLAGS_DVR_SERVICES  (0x02)  /*!< @brief Show in "Play DVR Services" */
#define F_XPLANNER_FLAGS_SCHEDULER_PURCHASES	(0x04)  /*!< @brief Show in "Purchases" */
#define F_XPLANNER_FLAGS_SCHEDULE_HISTORY		(0x08)  /*!< @brief Show in "History" */

#define F_XPLANNER_FLAGS_PLANNER	(0x10)  /*!< @brief Show in planner */
#define F_XPLANNER_FLAGS_ON_DEMAND_PLANNER	(0x20)  /*!< @brief Show in pVOD screens */

#define F_XPLANNER_FLAGS_USER		F_XPLANNER_FLAGS_SHOWINGS
#define F_XPLANNER_FLAGS_NETWORK	F_XPLANNER_FLAGS_DVR_SERVICES

/*****************************************************************************/
/* These values maps the bits in the #E_XCATALOG_PROP_EXPIRATION_POLICY bitmask property*/
#define F_XEXPIRATION_POLICY_IPPV	(0x01)  /*!< @brief Use IPPV expiration information */
#define F_XEXPIRATION_POLICY_PVOD	(0x02)  /*!< @brief Use pVOD expiration information */
#define F_XEXPIRATION_POLICY_PULL_VOD	(0x04) /*!< @brief Use PullVOD expiration information */

/*****************************************************************************/
/** @brief These values describe the possible booking types for #E_XCATALOG_PROP_BOOKING_TYPE property*/
typedef enum F_XBOOKING_TYPE_ {
    F_XBOOKING_TYPE_UNDEF = 0x00,   /*!< @brief Undefined booking type. */

    F_XBOOKING_TYPE_EXPLICIT = 0x01,    /*!< @brief Booking was performed explicitly by the viewer. */
    F_XBOOKING_TYPE_RECURRING = 0x02, /*!< @brief Whether the booking is recurring or single. */
    F_XBOOKING_TYPE_PUSH = 0x04,    /*!< @brief Content is pushed. */
    F_XBOOKING_TYPE_PULL = 0x08,    /*!< @brief Content is pulled. */
    F_XBOOKING_TYPE_SERIES = 0x100, /*!< @brief Content is part of a series. */
    F_XBOOKING_TYPE_FIND = 0x200,   /*!< @brief Content is "find" (i.e. part of a search). */
    F_XBOOKING_TYPE_OPTIONAL = 0x400,   /*!< @brief Content is an "optional" software download event (applies to DIRECTV only).*/

    F_XBOOKING_TYPE_LAST     /* dummy - last enum value */
} F_XBOOKING_TYPE;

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

	F_XBOOKING_STRATEGY_AUTOTUNE = 0x0100 /*!< @brief Book event for auto-tune (currently supported only in PSCLite)*/
} F_XBOOKING_STRATEGY;

#ifdef XTVSER_CONFIG_PSC_LITE
typedef XULONG      XBOOKING_STRATEGY; /*!< @brief Bit mask of the #F_XBOOKING_STRATEGY values */
#else /* XTVSER_CONFIG_PSC_LITE */
typedef XUCHAR      XBOOKING_STRATEGY; /*!< @brief Bit mask of the #F_XBOOKING_STRATEGY values */
#endif /* XTVSER_CONFIG_PSC_LITE.. #else */

/** @brief The IPVOD assets booking parameters (used when booking a new asset to XTV Services)*/
typedef struct XIPVOD_BOOKING_PARAMS_
{
	XULONG place_holder;   /*!< @brief place holder */

} XIPVOD_BOOKING_PARAMS;

/* @} */


/*****************************************************************************/
/* Catalog filter and sort functions */
/** @addtogroup x37_catalog_filter_sort  */
/* @{ */
/** @brief Possible filtering options for a catalog. This type should contain one of the values for filtering.  */
typedef int XFILTER_FUNC_TYPE;

#define    E_XFILTER_NONE ((XFILTER_FUNC_TYPE)0)      /*!< @brief Do not filter the catalog. */
#define    E_XFILTER_HIDDEN ((XFILTER_FUNC_TYPE)1)       /*!< @brief Filter only programs that are not marked as hidden. */
#define	   E_XFILTER_RESERVED_1 ((XFILTER_FUNC_TYPE)2)   /* reserved for future use */
#define	   E_XFILTER_RESERVED_2 ((XFILTER_FUNC_TYPE)3)   /* reserved for future use */
#define    E_XFILTER_HIDDEN_ONLY ((XFILTER_FUNC_TYPE)4)  /*!< @brief Filter only programs that are marked as hidden (the opposite of #E_XFILTER_HIDDEN) */
#define    E_XFILTER_RECORDED ((XFILTER_FUNC_TYPE)5)     /*!< @brief Filter only programs that are on the disk. */
#define    E_XFILTER_BOOKED ((XFILTER_FUNC_TYPE)6)       /*!< @brief Filter only programs in XTV Services that are not on the disk. */
#define    E_XFILTER_RECORD ((XFILTER_FUNC_TYPE)7)       /*!< @brief Filter all programs that are within the record category (past, present, future). */
#define    E_XFILTER_REMIND ((XFILTER_FUNC_TYPE)8)       /*!< @brief Filter all programs that are within the remind category (past, present, future). */
#define	   E_XFILTER_RESERVED_3 ((XFILTER_FUNC_TYPE)9)
#define    E_XFILTER_COPY ((XFILTER_FUNC_TYPE)10)         /*!< @brief Filter all programs marked as "to be copied to VCR". */
#define    E_XFILTER_CLIENT ((XFILTER_FUNC_TYPE)11) /*!< @brief Filter all programs that belong to the client owning the catalog. */
#define    E_XFILTER_SCHEDULE_EVENTS ((XFILTER_FUNC_TYPE)12) /*!< @brief Filter all programs that were booked by clients and come from the schedule. Note that this excludes review buffer and manual recording programs. */
#define    E_XFILTER_VIEWED ((XFILTER_FUNC_TYPE)13)   /*!< @brief Filter all viewed programs */
#define    E_XFILTER_REVIEW_BUFFER ((XFILTER_FUNC_TYPE)14)    /*!< @brief Filter all review buffer programs. */
#define    E_XFILTER_SAVE_FROM_REVIEW_BUFFER ((XFILTER_FUNC_TYPE)15)  /*!< @brief Filter all save from review buffer (SFRB) programs. */
#define    E_XFILTER_IPPV ((XFILTER_FUNC_TYPE)16)     /*!< @brief Filter all IPPV programs. */
#define    E_XFILTER_SOFTWARE_DOWNLOAD ((XFILTER_FUNC_TYPE)17) /*!< @brief Filter all programs that are within the software download category. */
#define	E_XFILTER_MANUAL_RECORD ((XFILTER_FUNC_TYPE)18)	/*!< @brief Filter all programs that are marked as manual recordings.*/
#define	E_XFILTER_RECORDED_BY_QUOTA ((XFILTER_FUNC_TYPE)19)/*!< @brief Filters all programs that contain programs on the disk from a specific quota.
								The quota is set with the XCATALOG_SetFilterData().*/
#define	E_XFILTER_NOT_CANCELLED ((XFILTER_FUNC_TYPE)20)	/*!< @brief Filter all programs that are not set as cancelled and are not marked as hidden. */
#define	E_XFILTER_NO_FOREGROUND ((XFILTER_FUNC_TYPE)21)	/*!< @brief Filter only background recording programs that are not marked as hidden. */
#define	E_XFILTER_NO_OTHER_FOREGROUND ((XFILTER_FUNC_TYPE)22)	/*!< @brief Filter all programs except for foreground recordings belonging to clients other than
									 the client owning the catalog. */
#define	E_XFILTER_HIDDEN_NO_OTHER_FG ((XFILTER_FUNC_TYPE)23)		/*!< @brief Filter programs not marked as hidden except for temporary and foreground recordings
										 belonging to clients other than the client owning the catalog. */
#define	E_XFILTER_RECORDED_NO_OTHER_FG ((XFILTER_FUNC_TYPE)24)		/*!< @brief Filter programs that are within the record category (#E_XFILTER_RECORDED) except for
										  temporary and foreground recordings belonging to clients other than the client owning
										 	the catalog. */
#define	E_XFILTER_VIEWED_NO_OTHER_FG ((XFILTER_FUNC_TYPE)25)		/*!< @brief Filter all viewed programs (#E_XFILTER_VIEWED) except for temporary and foreground
										 recordings belonging to clients other than the client owning the catalog. */
#define	E_XFILTER_SERIES_LINK ((XFILTER_FUNC_TYPE)26)		/*!< @brief Filter all program booked by series link. */
#define	E_XFILTER_BOOKED_CURR_RECORDING ((XFILTER_FUNC_TYPE)27)  /*!< @brief Filter in all booked and currently recording programs. */
#define	E_XFILTER_BOOKED_RECORDED ((XFILTER_FUNC_TYPE)28)		/*!< @brief Filter in all booked or recorded or currently recording events. */
#define	E_XFILTER_RECORDED_ALL ((XFILTER_FUNC_TYPE)29) /*!< @brief Filter all of the recorded and recording programs. */
#define	E_XFILTER_RECORDED_NON_VIEWED ((XFILTER_FUNC_TYPE)30) /*!< @brief Same as #E_XFILTER_RECORDED. */
#define	E_XFILTER_VIEWED_SERIES ((XFILTER_FUNC_TYPE)31) /*!< @brief Filter viewed events, which are part of a series. */
#define	E_XFILTER_VIEWED_NON_SERIES ((XFILTER_FUNC_TYPE)32) /*!< @brief Filter viewed events, which are not part of a series. */
#define	E_XFILTER_RECORDED_NON_VIEWED_SERIES ((XFILTER_FUNC_TYPE)33) /*!< @brief Filter non-viewed events, which are part of a series. */
#define	E_XFILTER_RECORDED_NON_VIEWED_NON_SERIES ((XFILTER_FUNC_TYPE)34) /*!< @brief Filter non-viewed events, which are not part of a series. */
#define	E_XFILTER_RECORDED_ALL_SERIES ((XFILTER_FUNC_TYPE)35) /*!< @brief Filter recorded/ing events which are part of a series. */
#define	E_XFILTER_RECORDED_ALL_NON_SERIES ((XFILTER_FUNC_TYPE)36) /*!< @brief Filter recorded/ing events which are not part of a series. */
#define	E_XFILTER_RECORDING_BOOKED ((XFILTER_FUNC_TYPE)37) /*!< @brief Filter recording/to be recorded programs. */
#define	E_XFILTER_RECORDED_ALL_FINISHED ((XFILTER_FUNC_TYPE)38) /*!< @brief Filter Finished recordings part or full. */
#define	E_XFILTER_COPY_AVAILABLE_NON_VIEWED ((XFILTER_FUNC_TYPE)39) /*!< @brief Events that have finished recording and answer the #E_XFILTER_RECORDED_NON_VIEWED criteria. */
#define	E_XFILTER_COPY_AVAILABLE_VIEWED ((XFILTER_FUNC_TYPE)40) /*!< @brief Events that have finished recording and answer the #E_XFILTER_VIEWED criteria. */
#define	E_XFILTER_COPY_AVAILABLE_NON_VIEWED_SERIES ((XFILTER_FUNC_TYPE)41)  /*!< @brief Events that have finished recording and answer the #E_XFILTER_RECORDED_NON_VIEWED_SERIES criteria. */
#define	E_XFILTER_COPY_AVAILABLE_NON_VIEWED_NON_SERIES ((XFILTER_FUNC_TYPE)42) /*!< @brief Events that have finished recording and answer the #E_XFILTER_RECORDED_NON_VIEWED_NON_SERIES criteria. */
#define	E_XFILTER_COPY_AVAILABLE_VIEWED_SERIES ((XFILTER_FUNC_TYPE)43)  /*!< @brief Events that have finished recording and answer the #E_XFILTER_VIEWED_SERIES criteria. */
#define	E_XFILTER_COPY_AVAILABLE_VIEWED_NON_SERIES ((XFILTER_FUNC_TYPE)44) /*!< @brief Events that have finished recording and answer the #E_XFILTER_VIEWED_NON_SERIES criteria. */
#define	E_XFILTER_COPY_AVAILABLE_ALL_SERIES ((XFILTER_FUNC_TYPE)45) /*!< @brief Events that have finished recording and answer the #E_XFILTER_RECORDED_ALL_SERIES criteria. */
#define	E_XFILTER_COPY_AVAILABLE_ALL_NON_SERIES ((XFILTER_FUNC_TYPE)46) /*!< @brief Events that have finished recording and answer the #E_XFILTER_RECORDED_ALL_NON_SERIES criteria. */
#define	E_XFILTER_ALL ((XFILTER_FUNC_TYPE)47)		/*!< @brief Filter nothing, all programs are included. */
#define	E_XFILTER_RECORD_AND_MARKED_DELETED ((XFILTER_FUNC_TYPE)48)	/*!< @brief All items that are within the record category (past, present, future) and events
											marked for deletion */
#define	E_XFILTER_LIVE_PAUSE ((XFILTER_FUNC_TYPE)49)		/*!< @brief events included in same live pause session as the event associated with the
									XPROGRAM_ID given by XCATALOG_SetFilterData */
#define	E_XFILTER_CLIENT_NOT_CANCELLED ((XFILTER_FUNC_TYPE)50) /*!< @brief all items that belong to the client owning the catalog and are not not set as cancelled */
#define	E_XFILTER_EPG_ALL ((XFILTER_FUNC_TYPE)51) /*!< @brief Filters in all programs which are relvant to the EPG. */
#define	E_XFILTER_BROADCAST ((XFILTER_FUNC_TYPE)52) /*!< @brief Filters in all broadcasted programs - programs that reach the STB via satellite / cable.  */
#define	E_XFILTER_IPVOD ((XFILTER_FUNC_TYPE)53) /*!< @brief Filter in IP-VOD programs */
#define	E_XFILTER_ALL_BY_QUOTA ((XFILTER_FUNC_TYPE)54) /*!< @brief Filters all programs that contain programs on the disk from a specific quota.
								The quota is set with the XCATALOG_SetFilterData().*/



#define XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START 500   /*!< @brief  begining of range for project specifc filter types */

#define XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_END 1000   /*!< @brief  end of range for project specifc filter types */

#define XFILTER_FUNC_TYPE_INTERNAL_RANGE_START 1001   /*!< @brief  begining of range for internal filter types */

#define XFILTER_FUNC_TYPE_INTERNAL_RANGE_END 2000   /*!< @brief  end of range for internal filter types */


/*****************************************************************************/
/* Catalog sort functions */

/** @brief Possible sorting options for a catalog. This type should contain one of the values for sorting.  */
typedef int XSORT_FUNC_TYPE;

#define	    E_XSORT_NONE ((XSORT_FUNC_TYPE)0)   /*!< @brief No sort is supplied. */
#define	    E_XSORT_TIME ((XSORT_FUNC_TYPE)1)   /*!< @brief Sort by event scheduled start time (and logical channel ID). */
#define		E_XSORT_RESERVED_1 ((XSORT_FUNC_TYPE)2)   /* reserved for future use */
#define		E_XSORT_RESERVED_2 ((XSORT_FUNC_TYPE)3)   /* reserved for future use */
#define	    E_XSORT_COPY_INDEX ((XSORT_FUNC_TYPE)4) /*!< @brief Sort by copy index. */
#define		E_XSORT_RESERVED_3 ((XSORT_FUNC_TYPE)5)
#define		E_XSORT_RESERVED_4 ((XSORT_FUNC_TYPE)6)
#define	    E_XSORT_ALPHABETICALLY ((XSORT_FUNC_TYPE)7) /*!< @brief Sort alphabetically by event name. */
#define	    E_XSORT_TIME_EXTENDED ((XSORT_FUNC_TYPE)8)  /*!< @brief Sort by event extended start time. */
#define		E_XSORT_VISIBILITY_WINDOW ((XSORT_FUNC_TYPE)9) /*!< @brief Sort according to visibility window start, from latest to earliest. */
#define		E_XSORT_SIGNUP_HANDLE ((XSORT_FUNC_TYPE)10) /*!< @brief Sort by signup handle id, and start time of event*/
#define		E_XSORT_RESERVED_5 ((XSORT_FUNC_TYPE)11) /* reserved */


#define XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START 500   /*!< @brief begining of range for project specifc sort types */

#define XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_END 1000   /*!< @brief end of range for project specifc sort types */

#define XSORT_FUNC_TYPE_INTERNAL_RANGE_START 1001   /*!< @brief begining of range for internal sort types */

#define XSORT_FUNC_TYPE_INTERNAL_RANGE_END 2000   /*!< @brief end of range for internal sort types */

/* @} */


/*****************************************************************************/
/** @addtogroup x37_catalog_data_operations  */
/* @{ */

/** @brief Booked program priority - uses #XULONG  to allow a wide priority range, depending on the specific  project's setting. */
typedef XULONG	XPRIORITY;
/* @} */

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
} XHISTORY_STATE;

/*****************************************************************************/

/** @brief These values describe the possible values for the #E_XCATALOG_PROP_SAVE_FROM_RB_EXTENT  property*/
typedef enum _XCATALOG_SAVE_FROM_RB_EXTENT
{
	E_XCATALOG_SAVE_FROM_RB_EXTENT_NONE = 0, /*!< @brief no part of the event will be saved from RB*/
	E_XCATALOG_SAVE_FROM_RB_EXTENT_FULL, 	/*!< @brief event will be fully saved from RB*/
	E_XCATALOG_SAVE_FROM_RB_EXTENT_SECTION, /*!< @brief only part of the event will be saved from RB*/

	E_XCATALOG_SAVE_FROM_RB_EXTENT_LAST	 /* dummy - last enum value */
}XCATALOG_SAVE_FROM_RB_EXTENT;
 /* @} */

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


/** @brief copy properties options */
typedef struct XCATALOG_COPY_PROP_OPTIONS_
{
	XCATALOG_COPY_PROP_ACTION action; /*!< @brief Action type */

	/** @brief action data */
	union {
		XULONG reserved;
	} action_data;
} XCATALOG_COPY_PROP_OPTIONS;

/* @} */


/*****************************************************************************/
/* XSETUP definitions section */

/** @addtogroup x37_setup */
/* @{ */

/** @brief LED possible modes */
typedef enum XLED_MODE_{
	E_XLED_MODE_OFF = 0,  /*!< @brief Spin LEDs are off. */
	E_XLED_MODE_NORMAL,   /*!< @brief All LEDs are working. */
	E_XLED_MODE_DEMO, /*!< @brief Special mode for demonstrating LED operations. */
	/* Customer specific */

	E_XLED_MODE_LAST	 /* dummy - last enum value */
} XLED_MODE;


/** @brief Deletion modes used by the application in case of a disk conflict. */
typedef enum XDEL_MODE_ {
	E_XDEL_MODE_AUTO=0,  /*!< @brief Automatic deletion in which the viewer is not warned of the deletion. */
	E_XDEL_MODE_WARN,    /*!< @brief Automatic deletion in which the viewer is warned of the deletion, and given a chance to stop the recording program a short time before the deletion occurs. */
	E_XDEL_MODE_MANUAL,  /*!< @brief No automatic deletion. The viewer is given the option to delete a program a short time before the recording is stopped. */
	/* Customer specific */

	E_XDEL_MODE_LAST	 /* dummy - last enum value */
} XDEL_MODE;
/* @} */

/*****************************************************************************/
/** @addtogroup x37_pvr  */
/* @{ */
/* XPVR definitions section */


#define XPVR_MAX_PROGRAM_RECORDINGS			(1)		/*!< @brief Maximum allowed number of simultaneous recordings of a program. */
#define XPVR_MAX_PROGRAM_PLAYBACKS			(8)		/*!< @brief Maximum allowed number of simultaneous playbacks of a program. */

#define XPVR_MAX_DESTINATION_XCONNECTIONS    (8) /*!< @brief Maximum allowed number of xconnections on a destination (display or network). */

typedef XULONG	XPVR_RB_HANDLE;	/*!< @brief A unique review buffer handle. */

#define XPVR_RB_HANDLE_ILLEGAL		(0xFFFFFFFF) /*!< @brief Illegal value for a review buffer handle. */

/** @brief connection type  */
typedef enum XPVR_XCON_TYPE_
{
	XPVR_XCON_TYPE_UNDEFINED = 0,
	XPVR_XCON_TYPE_RECORD,       /*!< @brief The connection is a recording connection. */
	XPVR_XCON_TYPE_LIVE,         /*!< @brief The connection is a live connection. */
	XPVR_XCON_TYPE_PLAY,        /*!< @brief The connection is a playback connection. */
	XPVR_XCON_TYPE_VOD_PLAY,    /*!< @brief The connection is a VOD playback connection. */

	XPVR_XCON_TYPE_LAST		/* Last value of the enum */

} XPVR_XCON_TYPE;

/** @brief connection status  */
typedef enum XPVR_XCON_STATUS_
{
	XPVR_XCON_STATUS_UNDEFINED = 0,
	XPVR_XCON_STATUS_CONFIG_ONLY,    /*!< @brief The connection is in the configuration stage. */
	XPVR_XCON_STATUS_ACTIVE,         /*!< @brief The connection is active. */
	XPVR_XCON_STATUS_STOPPED,        /*!< @brief The connection has been stopped (i.e. it is in the process of the stopping). */

	XPVR_XCON_STATUS_LAST		/* Last value of the enum */

} XPVR_XCON_STATUS;

/** @brief XPVR program info struct */
typedef struct XPVR_PROGRAM_INFO_ {
	int					num_rec_xcons;							/*!< @brief The number of program recordings. */
	XCONNECTION			rec_xcon[XPVR_MAX_PROGRAM_RECORDINGS];	/*!< @brief The program recording xconnections if active, or #XCONNECTION_INVALID if not active. */
	int					num_play_xcons;							/*!< @brief The number of program playbacks. */
	XCONNECTION			play_xcon[XPVR_MAX_PROGRAM_PLAYBACKS];	/*!< @brief The program playback xconnections if active, or #XCONNECTION_INVALID if not active. */
	XPVR_RB_HANDLE		rb_handle;								/*!< @brief The review buffer handle if the program is part of a review buffer, or #XPVR_RB_HANDLE_ILLEGAL. */
} XPVR_PROGRAM_INFO;

/* @} */

/** @addtogroup x37_pvr_deprecated */
/* @{ */

/** @brief connection streaming status, replaced by #XPVR_XCON_TYPE and #XPVR_XCON_STATUS*/
typedef enum XPVR_STREAM_STATUS_ {
    E_XPVR_STREAM_STATUS_IDLE = 0,    /*!< @brief The stream is idle */
    E_XPVR_STREAM_STATUS_PLAY_CONFIG_ONLY,   /*!< @brief The stream is configured for playback */
    E_XPVR_STREAM_STATUS_RECORD_CONFIG_ONLY,  /*!< @brief The stream is configured for recording */
    E_XPVR_STREAM_STATUS_LIVE_CONFIG_ONLY,     /*!< @brief The stream is configured for live viewing */
    E_XPVR_STREAM_STATUS_PLAY_ACTIVE,          /*!< @brief The stream is in the process of playback */
    E_XPVR_STREAM_STATUS_RECORD_ACTIVE,       /*!< @brief The stream is in the process of recording */
    E_XPVR_STREAM_STATUS_LIVE_ACTIVE              /*!< @brief The stream is in the process of live viewing */
} XPVR_STREAM_STATUS;

#ifdef XTVSER_CONFIG_37_BACKWARDS_COMPATIBILITY
/** @brief information regarding a connection - retained for backwards compatibility */
typedef struct _XPVR_XCON_INFO {
	XPVR_STREAM_STATUS stream; /*!< @brief the current streaming status on the given xconnection. */
	XPROGRAM_ID prog_id;       /*!< @brief the ProgramID of the item associated with the xconnection */
	XCONNID     conn_id;        /*!< @brief the #XCONNID associated with the specified XConnection */
	XDURATION file_duration;     /*!< @brief duration of the file used for that connection in msecs. */
	XDURATION file_cut_position; /*!< @brief The file's last cut position in milliseconds, if the file was cut from its start (e.g. review buffer file), or 0. */
	MW_XCONN_INFO mw_xconn_info; /*!< @brief middleware-specific connection information, such as the PMT handle for a specified recording */
} XPVR_XCON_INFO;

#else /* XTVSER_CONFIG_37_BACKWARDS_COMPATIBILITY */

/* @} */

/** @addtogroup x37_pvr  */
/* @{ */

/** @brief information regarding a connection */
typedef struct XPVR_XCON_INFO_ {
	XPVR_XCON_TYPE xcon_type; /*!< @brief The current type of the given xconnection. */
	XPVR_XCON_STATUS stream_status; /*!< @brief The current streaming status on the given xconnection. */
	XPROGRAM_ID prog_id;       /*!< @brief The Program ID of the item associated with the xconnection. */
	XCONNID     conn_id;        /*!< @brief The #XCONNID associated with the specified xconnection. */
	XDURATION file_duration;     /*!< @brief The duration of the file used for the specified connection (in milliseconds). */
	XDURATION file_cut_position; /*!< @brief The file's last cut position in milliseconds, if the file was cut from its start (e.g. review buffer file), or 0. */
	MW_XCONN_INFO mw_xconn_info; /*!< @brief Middleware-specific connection information, such as the PMT handle for a specified recording. */
} XPVR_XCON_INFO;

#endif /* XTVSER_CONFIG_37_BACKWARDS_COMPATIBILITY .. #else*/

#define XPVR_MAX_RB_RECORDINGS		XPVR_MAX_PROGRAM_RECORDINGS /*!< @brief The maximum number of allowed simultaneous recordings of a review buffer. */
#define XPVR_MAX_RB_PLAYBACKS		XPVR_MAX_PROGRAM_PLAYBACKS /*!< @brief The maximum number of allowed simultaneous playbacks of a review buffer. */

/** @brief review buffer info struct */
typedef struct XPVR_RB_INFO_ {
	XLOCATOR	dest;				/*!< @brief The destination to which the review buffer relates (i.e. the destination of the related live viewing). */
	int			num_rec_xcons;		/*!< @brief The number of program recordings. */
	XCONNECTION rec_xcon[XPVR_MAX_RB_RECORDINGS];	/*!< @brief The review buffer recording xconnections if active, or #XCONNECTION_INVALID if not active. */
	int			num_play_xcons;		/*!< @brief The number of program playbacks. */
	XCONNECTION play_xcon[XPVR_MAX_RB_PLAYBACKS];	/*!< @brief The review buffer playback xconnections if active, or #XCONNECTION_INVALID if not active. */
	XPROGRAM_ID current_prog_id;	/*!< @brief The program ID of the current review buffer program. */
	int			num_items;			/*!< @brief The total number of events in the review buffer. */
	int			num_save_items;		/*!< @brief The number of saved events in the review buffer. */
} XPVR_RB_INFO;


/** @brief The version of the review buffer configuration structure. */
typedef enum XPVR_RB_CONFIG_TYPE_ {
	E_XPVR_RB_CONFIG_TYPE_UNDEF = 0,
	E_XPVR_RB_CONFIG_TYPE_VERSION1,    /*!< @brief The initial structure. */
	E_XPVR_RB_CONFIG_TYPE_LAST
} XPVR_RB_CONFIG_TYPE;

/** @brief The review buffer's start configuration structure. */
typedef struct XPVR_RB_CONFIG_ {
	XPVR_RB_CONFIG_TYPE version; /*!< @brief The version of the structure definition used by the client when calling XPVR_RB_StartReviewBuffer(). */
} XPVR_RB_CONFIG;


/** @brief live viewing actions optional flags */
typedef enum XPVR_LIVE_TUNER_ {
	F_XPVR_LIVE_TUNER_NONE=0,
	F_XPVR_LIVE_RESERVED_1 = 0x01, /* reserved value */
	F_XPVR_LIVE_TUNER_ALLOCATE = 0x02,   /*!< @brief XTV Services should allocate the tuner resources internally. */
	F_XPVR_LIVE_TUNER_CONFIGURE =  0x04, /*!< @brief XTV Services should handle the configuration stage of the connection. This flag can be turned on only
										   if #F_XPVR_LIVE_TUNER_ALLOCATE is turned on.*/
	F_XPVR_LIVE_TUNER_RUN =  0x08,       /*!< @brief XTV Services is responsible for starting the streams on the xconnection. This flag can be turned on
										   only if #F_XPVR_LIVE_TUNER_ALLOCATE and #F_XPVR_LIVE_TUNER_CONFIGURE are turned on*/
	F_XPVR_LIVE_TUNER_NO_RETUNE =  0x10, /*!< @brief If the current live viewing is for the same service and tuner, XTV Services should not retune. */
	F_XPVR_LIVE_TUNER_BACKGROUND =  0x20 /*!< @brief XTV Services should perform live tuning in the background, without display. This flag cannot be turned
										   on if #F_XPVR_LIVE_TUNER_RUN is turned on. */
} XPVR_LIVE_TUNER;


/** @brief live viewing strategy optional flags */
typedef enum XPVR_LIVE_STRATEGY_ {
	F_XPVR_LIVE_STRATEGY_NONE=0,
    F_XPVR_LIVE_STRATEGY_FORCE_TUNE = 0x01, /*!< @brief XTV Services should allocate a tuner for the live request, even if both tuners are occupied. */
    F_XPVR_LIVE_STRATEGY_EXCLUSIVE = 0x02, /*!< @brief The tuner should be allocated to live viewing only, and cannot be used for recording. */
    F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE = 0x04, /*!< @brief In case of conflict, the live request will be queued and executed when resources
												 are freed. The status returned in such case will be #XSTATUS_OK_TUNER_DEFERRED.
												 If this flag is not set, the application is responsible for requesting the live
												 viewing again when the conflict is resolved. */
	F_XPVR_LIVE_STRATEGY_USE_TUNER = 0x08, /*!< @brief  Tuning should be performed specifically on the given tuner. */
	F_XPVR_LIVE_STRATEGY_MONITOR = 0x10, /*!< @brief  XTV Services will inform the application when the live is about to be
										  		stopped due to a conflict. */
	F_XPVR_LIVE_STRATEGY_ALLOW_SNATCH = 0x20 /*!< @brief  XTV Services may stop the live viewing session automatically. In this case the application
											  		will receive the #E_XPVR_NOTIFY_LIVE_SNATCHED notification. */
} XPVR_LIVE_STRATEGY;


/** @brief signal status of the STB */
typedef enum XPVR_TUNING_STATE_ {
	E_XPVR_TUNING_STATE_UNDEF = 0,
	E_XPVR_TUNING_STATE_SUCCEEDED,    /*!< @brief The STB has been successfully tuned to the live signal. */
	E_XPVR_TUNING_STATE_FAILED        /*!< @brief the STB is not tuned to live signal. */
} XPVR_TUNING_STATE;


/** @brief PVR enable possibilities */
typedef enum XPVR_ENABLED_TYPE_ {
	XPVR_ENABLED_TYPE_UNDEF = 0,

	XPVR_ENABLED_TYPE_ALL, /*!< @brief Enable/disable all of the PVR activities. */
	XPVR_ENABLED_TYPE_RECORD_PLAY, /*!< @brief enable/disable all kind of activities except live */

	XPVR_ENABLED_TYPE_LAST /* dummy - last enum value */
} XPVR_ENABLED_TYPE;


/** @brief PVR enable related information */
typedef struct XPVR_ENABLED_INFO_ {
	XPVR_ENABLED_TYPE		enabled_type; /*!< @brief type of enabling */
	XRECORD_REASON			enable_reason;	/*!< @brief reason for disabling/ enabling pvr - to be set in the catalog*/
	XULONG	reserved;
} XPVR_ENABLED_INFO;

/** @brief version of the play config structure */
typedef enum XPVR_PLAY_CONFIG_TYPE_ {
	E_XPVR_PLAY_CONFIG_TYPE_UNDEF = 0,
	E_XPVR_PLAY_CONFIG_TYPE_VERSION1,    /*!< @brief The initial structure */
	E_XPVR_PLAY_CONFIG_TYPE_LAST
} XPVR_PLAY_CONFIG_TYPE;

/** @brief Playback start configuration struct */
typedef struct XPVR_PLAY_CONFIG_ {
	XPVR_PLAY_CONFIG_TYPE version; /*!< @brief The version of the structure definition used by the client. */
  	XLONG            speed;  /*!< @brief The speed at which to start playing the program.
 				The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed. */
  	XPOSITION_OFFSET origin; /*!< @brief The point from which the position_in_ms is derived.*/
  	XLONG            position_in_ms; /*!< @brief The offset from which to play (in milliseconds).*/
	XBOOL is_preview_mode; /*!< @brief Whether playback is in preview mode, in which the playback will not affect any persistent data stored by the XPVR */
} XPVR_PLAY_CONFIG;

/** @brief version of the VOD play config structure */
typedef enum XPVR_VOD_PLAY_CONFIG_TYPE_ {
	E_XPVR_VOD_PLAY_CONFIG_TYPE_UNDEF = 0,
	E_XPVR_VOD_PLAY_CONFIG_TYPE_VERSION1,    /*!< @brief The initial structure */
	E_XPVR_VOD_PLAY_CONFIG_TYPE_LAST
} XPVR_VOD_PLAY_CONFIG_TYPE;

/** @brief VOD playback start configuration struct */
typedef struct XPVR_VOD_PLAY_CONFIG_ {
	XPVR_VOD_PLAY_CONFIG_TYPE version; /*!< @brief The version of the structure definition used by the client. */
  	XLONG            speed;  /*!< @brief The speed at which to start playing the program.
 				The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed. */
  	XPOSITION_OFFSET origin; /*!< @brief The point from which the position_in_ms is derived.*/
  	XLONG            position_in_ms; /*!< @brief The offset from which to play (in milliseconds).*/
	XBOOL is_preview_mode; /*!< @brief Whether playback is in preview mode, in which the playback will not affect any persistent data stored by the XPVR */
	XPROGRAM_ID			prog_id; /*!< @brief Catalog program id corresponding to the VOD play item. #XPROGRAM_ID_ILLEGAL if there is no corresponding program.*/
} XPVR_VOD_PLAY_CONFIG;

/** @brief version of the live config structure */
typedef enum XPVR_LIVE_CONFIG_TYPE_ {
	E_XPVR_LIVE_CONFIG_TYPE_UNDEF = 0,
	E_XPVR_LIVE_CONFIG_TYPE_VERSION1,    /*!< @brief The initial structure */
	E_XPVR_LIVE_CONFIG_TYPE_LAST
} XPVR_LIVE_CONFIG_TYPE;

/** @brief Live viewing start configuration struct */
typedef struct XPVR_LIVE_CONFIG_ {
	XPVR_LIVE_CONFIG_TYPE version; /*!< @brief The version of the structure definition used by the client. */
  	XULONG          	action;  /*!< @brief The action XTV Services is expected to take for this live viewing request, a bit mask of #XPVR_LIVE_TUNER values. */
  	XULONG          	strategy; /*!< @brief The strategy XTV Services should apply to this live viewing request, a bit mask of #XPVR_LIVE_STRATEGY values. */
  	XPRIORITY       	priority; /*!< @brief The priority assigned to this live viewing request, to be used in case of conflict. */
	int specific_physical_tuner; /*!< @brief The specific tuner to tune for, to be used when #F_XPVR_LIVE_STRATEGY_USE_TUNER is set. */
} XPVR_LIVE_CONFIG;


#define XPVR_MAX_DESTINATION_XCLIENTS    8 /*!< @brief The maximum number allowed for active clients connected to a destination (display or network). */

#define XPVR_MAX_XCLIENT_DESTINATIONS    8 /*!< @brief The maximum number allowed for destinations connected to a client. */
/* @} */

/*****************************************************************************/
/* XCLIENT definitions section */
/** @addtogroup x37_client  */
/* @{ */

/** @brief a client ID */
typedef XULONG		XCLIENT_ID;

#define XCLIENT_ILLEGAL_ID	(0xffffffff) /*!< @brief client ID illegal value */

#define XCLIENT_DEFAULT_CLIENT_NAME "Default"  /*!< @brief name of default client */

/** @brief client event notification callback types */
typedef enum XCLIENT_NOTIFY_TYPE_ {
	E_XCLIENT_NOTIFY_TYPE_NONE=0,
	E_XCLIENT_NOTIFY_TYPE_FUNCTION,		/*!< @brief The callback function to be used for native code clients. */
	E_XCLIENT_NOTIFY_TYPE_EPG_APP,		/*!< @brief The notification mechanism used by non-native EPG applications. */
	E_XCLIENT_NOTIFY_TYPE_INTERACTIVE_APP,	/*!< @brief The notification mechanism used by interactive applications. */

	/* TBD other notification types */

	E_XCLIENT_NOTIFY_TYPE_LAST /* enum last value */
} XCLIENT_NOTIFY_TYPE;


/* client notify callback function */

typedef struct XNOTIFY_PAYLOAD_ XCLIENT_notifyParams;  /*!< @brief notification parameters  */
/** @brief Type of client notify callback function {ASYNC}
 	@param[in] client_id ID of the client whose callback function is being called
 	@param[in] params Notification information
	@return #XSTATUS_OK             Upon successful completion.
	@return Other #XSTATUS value if an error occurred.
 */
typedef XSTATUS (* XCLIENT_notifyFUNC) /* \XRPC_CB ASYNC */ (XCLIENT_ID client_id, XCLIENT_notifyParams *params /* \XRPC IN */);


/** @brief Message groups for which the client wants to receive notifications. */
typedef enum XCLIENT_MSG_GROUP_ {
    F_XCLIENT_MSG_GROUP_NONE=0,		/*!< @brief Do not notify the client of events. */

    F_XCLIENT_MSG_GROUP_CATALOG_ADD = 0x01,		/*!< @brief Notify the client when catalog add events occur. */
    F_XCLIENT_MSG_GROUP_CATALOG_DELETE = 0x02,		/*!< @brief Notify the client when catalog deletion events occur.  */
    F_XCLIENT_MSG_GROUP_CATALOG_UPDATE = 0x04,		/*!< @brief Notify the client when catalog update events occur.  */

    F_XCLIENT_MSG_GROUP_CATALOG_RECORD = 0x08,		/*!< @brief Notify the client when catalog recording events occur.  */
    F_XCLIENT_MSG_GROUP_CATALOG_REMINDER = 0x10,	/*!< @brief Notify the client when catalog reminder events occur.  */
    F_XCLIENT_MSG_GROUP_CATALOG_AUTOTUNE = 0x20,         /*!< @brief Notify client about catalog auto-tune start/end time*/

    F_XCLIENT_MSG_GROUP_PVR_RECORD = 0x0100,		/*!< @brief Notify the client when recording connections occur. */
    F_XCLIENT_MSG_GROUP_PVR_PLAY = 0x0200,		/*!< @brief Notify the client when playback connections occur. */
    F_XCLIENT_MSG_GROUP_PVR_TUNE = 0x0400,		/*!< @brief Notify the client when tuning (live viewing) connections occur. */
	F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER = 0x0800,	/*!< @brief Notify the client about review buffer events, such as review buffer starting and stopping. */
	F_XCLIENT_MSG_GROUP_PVR_GENERAL = 0x01000, /*!< @brief Notify client about pvr general events */

    F_XCLIENT_MSG_GROUP_RESERVED_1 = 0x010000,	/* reserved value */
    F_XCLIENT_MSG_GROUP_RESERVED_2 = 0x020000,	/* reserved value */

	F_XCLIENT_MSG_GROUP_XRCM_CONFLICT_OCCURRED = 0x040000,	/*!< @brief Notify the client about XRCM conflicts. */

	F_XCLIENT_MSG_GROUP_XCLIENT_EVENTS = 0x100000,	/*!< @brief Notify the client about XCLIENT events, for example when a client is added, removed, opened, or closed.*/

	F_XCLIENT_MSG_GROUP_XSETUP_EVENTS = 0x200000,	/*!< @brief Notify the client about XSETUP events, for example when setup values change. */

	F_XCLIENT_MSG_GROUP_XUTIL_EVENTS = 0x400000,	    /*!< @brief Notify the client about XUTIL events, for example when disk check results are returned. */

	F_XCLIENT_MSG_GROUP_XDEVICEMAN_EVENTS = 0x800000, /*!< @brief Notify the client about XDEVICEMAN events, for example when disk switches ON/OFF. */

	F_XCLIENT_MSG_GROUP_XPUSH_EVENTS = 0x01000000, /*!< @brief Notify the client about xpush events */

	F_XCLIENT_MSG_GROUP_EPG_APP_EVENTS = 0x10000000,	/*!< @brief Notify client about internal EPG events */

	F_XCLIENT_MSG_GROUP_INTERACTIVE_APP_EVENTS = 0x20000000	/*!< @brief Notify client about internal interactive events  */

	/* IMPORTANT: The F_XCLIENT_MSG_GROUP_ALL (0xFFFFFFFF) are defined below since the enum range is not XULONG in some compilers.  */
} XCLIENT_MSG_GROUP;

#define F_XCLIENT_MSG_GROUP_ALL (0xFFFFFFFF)		/*!< @brief Notify client of all events. */

 /** @brief A bitwise OR of the #XCLIENT_MSG_GROUP groups. */
typedef XULONG		XCLIENT_EVENT_MASK;


/** @brief client notifications filter type */
typedef enum XCLIENT_NOTIFY_FILTER_TYPE_ {
	XCLIENT_NOTIFY_FILTER_TYPE_UNDEF = 0,

	XCLIENT_NOTIFY_FILTER_TYPE_BOOKING_CLIENT,  /*!< @brief Used for filtering messages on programs that clients want to receive only if its their booking. */

	XCLIENT_NOTIFY_FILTER_TYPE_DESTINATION, /*!< @brief Used for filtering messages on xconnections that clients want to receive only if
											 they are connected to the given destination. */

	XCLIENT_NOTIFY_FILTER_TYPE_LAST
} XCLIENT_NOTIFY_FILTER_TYPE;


/** @brief client notifications filter data */
typedef struct XCLIENT_NOTIFY_FILTER_DATA_ {

	XCLIENT_NOTIFY_FILTER_TYPE type; /*!< @brief Type of notification filtering */

	/** @brief Extra data for the notification filtering. */
	union filter_data_{
		XCLIENT_ID	booking_client_id; /*!< @brief Booking client ID for #XCLIENT_NOTIFY_FILTER_TYPE_BOOKING_CLIENT. */
		XLOCATOR	*destination; /*!< @brief Destination for #XCLIENT_NOTIFY_FILTER_TYPE_DESTINATION. */
	} filter_data;

} XCLIENT_NOTIFY_FILTER_DATA;


/*****************************************************************************/
/** @brief client database properties */
typedef enum XCLIENT_PROP_ {
    E_XCLIENT_PROP_ID,        /*!< @brief The unique client ID number
								 @prop_type numeric, size: #XULONG */
    E_XCLIENT_PROP_NAME,                /*!< @brief client unique name
										 * @prop_type string, max size = #XCLIENT_MAX_NAME_LEN */
    E_XCLIENT_PROP_MAX_PRIORITY,        /*!< @brief maximum priority allowed for client bookings
								 			@prop_type numeric, size: #XLONG */
    E_XCLIENT_PROP_MIN_PRIORITY,        /*!< @brief minimum priority allowed for client bookings
								 		@prop_type numeric, size: #XLONG */
    E_XCLIENT_PROP_BOOKING_PRIORITY,    /*!< @brief default priority for client bookings
								 		@prop_type numeric, size: #XLONG */
    E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS,      /*!< @brief Event notify mask: Which event groups to notify of changes for all catalog events.
								 		@prop_type numeric, size: #XULONG */
    E_XCLIENT_PROP_EVENT_MASK_PRIVATE_ITEMS,  /*!< @brief Event notify mask: Which event groups to notify of changes for client private events.
								 		@prop_type numeric, size: #XULONG */
    E_XCLIENT_PROP_VERSION,       /*!< @brief client version number
								 		@prop_type numeric, size: #XULONG */
    E_XCLIENT_PROP_EVENT_MASK_XCON_DESTINATION,  /*!< @brief Event notify mask: Which event groups to notify of changes for client destinations
								 					@prop_type numeric, size: #XULONG */
    E_XCLIENT_PROP_RESERVED_1,    /* Reserved for internal use */
    E_XCLIENT_PROP_RESERVED_2,    /* Reserved for internal use */
    E_XCLIENT_PROP_RESERVED_3,    /* Reserved for internal use */
    E_XCLIENT_PROP_RESERVED_4,    /* Reserved for internal use */
    E_XCLIENT_PROP_APP_DATA_CACHED,    /*!< @brief Application private data - primary (cached)
										  @prop_type #XDATA, max size = #XCLIENT_APP_DATA_CACHED_LEN */
    E_XCLIENT_PROP_RESERVED_5,    /* Reserved for internal use */
    E_XCLIENT_PROP_APP_DATA_EXTENDED,  /*!< @brief Application private data - extended
										  @prop_type #XDATA, max size = #XCLIENT_APP_DATA_EXTENDED_LEN */
    E_XCLIENT_PROP_LAST    /* dummy - indicates last prop */
} XCLIENT_PROP;


#define XCLIENT_MAX_NAME_LEN	(21) /*!< @brief The maximum length of the client name. */

#define XCLIENT_APP_DATA_CACHED_LEN		(64) /*!< @brief The maximum length of the #E_XCLIENT_PROP_APP_DATA_CACHED client property. */

#define XCLIENT_APP_DATA_EXTENDED_LEN		(256) /*!< @brief The maximum length of the #E_XCLIENT_PROP_APP_DATA_EXTENDED client property. */
/* @} */

/*****************************************************************************/
/* XQUOTA definitions section */

/** @addtogroup x37_quota  */
/* @{ */

/** @brief disk quota ID,  currently #XQUOTA_ID must be defined between 0 to #XQUOTA_MAX_QUOTAS - 1 */
typedef XULONG	XQUOTA_ID;

#define XQUOTA_MAX_QUOTAS		(64) /*!< @brief The maximum number of supported disk quotas. */


#define XQUOTA_ID_ILLEGAL		(0xFFFFFFFF) /*!< @brief Illegal quota ID value. */
#define XQUOTA_ID_DEFAULT		(0) /*!< @brief The default quota ID. */
#define XQUOTA_ID_USER			(1) /*!< @brief The user quota ID. */
#define XQUOTA_ID_NETWORK		(2) /*!< @brief The  network quota ID */
/* @} */

/*****************************************************************************/
/* XKEYWORDS definitions section */
/** @addtogroup x37_keywords  */
/* @{ */

/** @brief Keyword view handle */
typedef void	*XKEYWORDS_HANDLE;

#define XKEYWORDS_HANDLE_ILLEGAL       ((XKEYWORDS_HANDLE) 0) /*!< @brief Illegal keywords handle value */

/*---------------------------------------------------------------------------*/
/* keyword tables */
/** @brief possible keywords tables in the system */
typedef enum _XKEYWORDS_TABLE {
	E_XKEYWORDS_TABLE_UNDEF = 0,
	E_XKEYWORDS_TABLE_CATEGORY,    /*!< @brief category names table */
	E_XKEYWORDS_TABLE_CREDIT,      /*!< @brief credit names table */
	E_XKEYWORDS_TABLE_LAST
} XKEYWORDS_TABLE;

#define XKEYWORDS_MAX_CATEGORY_RECORDS		(200)    /*!< @brief The maximum number of records available for the category names table. */
#define XKEYWORDS_MAX_CREDIT_RECORDS		(2000)  /*!< @brief The maximum number of records available for the credit names table. */

/*---------------------------------------------------------------------------*/
/* keyword table keys */

/**  @brief Data for key identifying to category names table */
typedef struct _XKEYWORDS_CATEGORY_KEY
{
	XUSHORT category_label_index;	/*!< @brief The index given by the viewer. */
}XKEYWORDS_CATEGORY_KEY;

/** @brief Data for key identifying to credit names table */
typedef struct _XKEYWORDS_CREDIT_KEY
{
	XUSHORT name_text_index;	/*!< @brief The unique index generated automatically by the database. */
}XKEYWORDS_CREDITS_KEY;

/** @brief The key identifying an entry for the keywords table. */
typedef struct _XKEYWORDS_KEY{
	XKEYWORDS_TABLE		table;  /*!< @brief Identifies the table this key data belongs to. */
	/** @brief Data for the key, per table type. */
	union _key_type_union {
		XKEYWORDS_CATEGORY_KEY	category_key;    /*!< @brief  Data for key identifying an entry in the category names table. */
		XKEYWORDS_CREDITS_KEY	credit_key;   /*!< @brief Data for key identifying an entry in the credit names table. */
	} key_type;
}XKEYWORDS_KEY;



#define XKEYWORDS_KEY_IS_VALID(key)		((key).table != E_XKEYWORDS_TABLE_UNDEF)  /*!< @brief check whether #XKEYWORDS_KEY contains invalid value */

#define XKEYWORDS_KEY_INVALIDATE(key)	((key).table = E_XKEYWORDS_TABLE_UNDEF)  /*!< @brief Set #XKEYWORDS_KEY to invalid value */


/*---------------------------------------------------------------------------*/
/* keyword tables data */


#define XKEYWORDS_CATEGORY_LABEL_STRING_MAX	(255)  /*!< @brief The maximum value of text for the #XKEYWORDS_CATEGORY_DATA category_label_string parameter. */
/** @brief Data for an entry belonging to the credit names table. */
typedef struct _XKEYWORDS_CATEGORY_DATA
{
	XUSHORT category_label_index;     /*!< @brief The index of category label. */
	XCHAR	category_label_string[XKEYWORDS_CATEGORY_LABEL_STRING_MAX];    /*!< @brief The text for the category. */
}XKEYWORDS_CATEGORY_DATA;

/** @brief The maximum value of text for the #XKEYWORDS_CREDITS_DATA name_text parameter. */
#define XKEYWORDS_TBL_CREDIT_NAME_TEXT_MAX	(255)
/** @brief Data for the entry belonging to credit names table. */
typedef struct _XKEYWORDS_CREDIT_DATA
{
	XUSHORT name_label_index; /*!< @brief Type = actor, producer, etc. */
	XCHAR	name_text[XKEYWORDS_TBL_CREDIT_NAME_TEXT_MAX];    /*!< @brief The text describing the label. */
}XKEYWORDS_CREDITS_DATA;

/** @brief Data for a specific entry in the keywords table */
typedef struct _XKEYWORDS_DATA {
	XKEYWORDS_TABLE		table;       /*!< @brief Identifies the table to which this data entry belongs.  */
	/** @brief  Data for a keyword table entry. */
	union _key_data_union {
		XKEYWORDS_CATEGORY_DATA	category_data;   /*!< @brief Data for the entry belonging to the category names table. */
		XKEYWORDS_CREDITS_DATA	credit_data;   /*!< @brief Data for the entry belonging to credit names table. */
	} key_data;
} XKEYWORDS_DATA;

#define XKEYWORDS_DATA_IS_VALID(data)		((data).table != E_XKEYWORDS_TABLE_UNDEF) /*!< @brief check whether #XKEYWORDS_DATA contains invalid value */

#define XKEYWORDS_DATA_INVALIDATE(data)		((data).table = E_XKEYWORDS_TABLE_UNDEF) /*!< @brief Set #XKEYWORDS_DATA to invalid value */

/** @brief The largest string of the two tables.*/
/*   NOTE: When the values change, this definition must be updated. */
#define XKEYWORDS_STRING_MAX	XKEYWORDS_TBL_CREDIT_NAME_TEXT_MAX


/*---------------------------------------------------------------------------*/
/* filter data */
/** @brief Possible type of filters */
typedef enum XKEYWORDS_FILTER_TYPE_ {
	E_XKEYWORDS_FILTER_TYPE_UNDEF = 0,

	E_XKEYWORDS_FILTER_STRING_STARTS_WITH,	/*!< @brief Filter all keywords whose text starts with the given string. */
	E_XKEYWORDS_FILTER_NUMBER_EQUALS,		/*!< @brief Filter all keywords whose number equals the given number. */

	/* TBD other filter types */

	E_XKEYWORDS_FILTER_TYPE_LAST

} XKEYWORDS_FILTER_TYPE;

/** @brief Data defining how to filter the keywords data.  */
typedef struct XKEYWORDS_FILTER_DATA_ {

	XKEYWORDS_FILTER_TYPE type;     /*!< @brief The type of filter. */

	/** @brief The extra data for the filter. */
	union _filter_data_union{

		XCHAR string[XKEYWORDS_STRING_MAX];	/*!< @brief The string to be used for text type filters. */
		XULONG number;						/*!< @brief The string to be used for numeric type filters. */
	} data;

} XKEYWORDS_FILTER_DATA;


/*---------------------------------------------------------------------------*/
/* sort data */
/** @brief The sort types used for the keyword database. */
typedef enum XKEYWORDS_SORT_TYPE_ {
	E_XKEYWORDS_SORT_TYPE_UNDEF = 0,

	E_XKEYWORDS_SORT_TYPE_AB,		/*!< @brief Sort alphabetically first, and then numerically.*/
	E_XKEYWORDS_SORT_TYPE_NUMERICALLY,/*!< @brief Sort numerically first, and then alphabetically.*/

	/* TBD other sort types */

	E_XKEYWORDS_SORT_TYPE_LAST

} XKEYWORDS_SORT_TYPE;

/** @brief Data defining how to sort the keyword data. */
typedef struct XKEYWORDS_SORT_DATA_ {

	XKEYWORDS_SORT_TYPE type;       /*!< @brief type of sorting */

	/** @brief Extra data for the sorting type. */
	union _sort_data_union {

		XBOOL do_reverse;	/*!< @brief XTRUE if the sort is reverse - from highest to lowest; XFALSE if the sort is from lowest to highest. */

	} data;

} XKEYWORDS_SORT_DATA;

/* @} */

/*****************************************************************************/
/* XRCM definitions section */
/*****************************************************************************/
/** @addtogroup x37_rcm */
/* @{ */

/**************************** specific ***************************************/


/** @brief Used by the EPG in Disk Immediate Conflict, to determine behavior in Disk
Immediate Conflict OSD timeout */
typedef enum _E_XRCM_DISK_CONF_MODE
{
	E_XRCM_DISK_CONF_MODE_UNDEF = 0,

	E_XRCM_DISK_CONF_MODE_SUGGESTION, /*!< @brief In OSD timeout - stop suggested recording */

	E_XRCM_DISK_CONF_MODE_WARNING, /*!< @brief In OSD timeout - delete suggested recording */

	E_XRCM_DISK_CONF_MODE_LAST

} E_XRCM_DISK_CONF_MODE;

/** @brief Additional conflict information for conflicts of type
#E_XRCM_TYPE_DISK_IMMEDIATE and #E_XRCM_TYPE_DISK_SAVE. */
typedef struct _XRCM_DISK_IMMEDIATE_CONFLICT_ADDITIONAL_INFO
{

	E_XRCM_DISK_CONF_MODE	mode; /*!< @brief Relevant only for conflicts of type #E_XRCM_TYPE_DISK_IMMEDIATE */
    XQUOTA_ID               quota_id;  /*!< @brief Relevant Disk quota for the conflict */
} XRCM_DISK_IMMEDIATE_CONFLICT_ADDITIONAL_INFO;

/** @brief Conflict information for jobs that have a corresponding entry in the catalog */
typedef struct _XRCM_CATALOG_ITEM_CONFLICT_INFO
{
	XPROGRAM_ID			program_id; /*!< @brief Program ID of catalog entry corresponding with a job */
} XRCM_CATALOG_ITEM_CONFLICT_INFO;

/** @brief Conflict information for live viewing jobs */
typedef struct _XRCM_LIVE_CONFLICT_INFO
{
	XLOCATOR 			src; /*!< @brief Source #XLOCATOR of the live viewing. */
	XLOCATOR 			dest; /*!< @brief Destination #XLOCATOR of the live viewing. */
	XPVR_LIVE_CONFIG	config_params; /*!< @brief Configuration parameters of the live viewing */
} XRCM_LIVE_CONFLICT_INFO;


/** @brief Specific conflict information. May be used both for providing and retrieving
conflict information. */
typedef union _XRCM_CONFLICT_SPECIFIC_INFO
{
    XRCM_CATALOG_ITEM_CONFLICT_INFO		cat_item_info; /*!< @brief  Information on catalog items. Field is relevant for conflict type
    														#E_XRCM_TYPE_TUNER_BOOKING or #E_XRCM_TYPE_DISK_BOOKING. */
	XRCM_LIVE_CONFLICT_INFO				live_info;    /*!< @brief  Information on live viewing. Field is relevant for conflict type
    													#E_XRCM_TYPE_TUNER_IMMEDIATE. */
} XRCM_CONFLICT_SPECIFIC_INFO;

/** @brief Parameter providing information regarding conflicts of type
#E_XRCM_TYPE_DISK_IMMEDIATE and #E_XRCM_TYPE_DISK_SAVE. */
typedef union _XRCM_CONFLICT_ADDITIONAL_INFO
{
	XRCM_DISK_IMMEDIATE_CONFLICT_ADDITIONAL_INFO disk_info;  /*!< @brief Additional information regarding disk-related conflicts. */
} XRCM_CONFLICT_ADDITIONAL_INFO;

/** @brief Predefined project-specific conflict query types. Each query type can be used
in conjunction with a specific conflict type */
typedef enum _XRCM_QUERY_TYPE
{

	E_XRCM_QUERY_TYPE_UNDEF = 0,


	E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED, /*!< @brief Returns the lowest priority recording jobs which cancellation is
	necessary in order to resolve the clash, and that their cancellation
	will allow the new recording to run.
	Jobs that are not affected by the clash will not be returned by
	this query, i.e. recordings that are not predicted to succeed in the
	time frame induced by the new recording.

	Resolving the conflict means that the new job will run, and all remaining
	jobs that were expected to succeed prior to the new booking will have
	enough resources to run. @n
	The check is done within the time frame of the booked job, and therefore does not
	predict accurately which jobs would run, e.g. if a participating recording would
	fail due to other recordings that end prior to the beginning of the booked recording,
	it may still be considered as expected to succeed.
	The jobs returned by this query are sorted by priority rules presented
	in XT-T314. List is returned in descending order so that highest
	priority jobs are returned first.

	@note
		- This query type is applicable only for conflicts of type
		#E_XRCM_TYPE_TUNER_BOOKING.
		- Opening a query of this type is considered an error if the same
		conflict handle was previously used to open a
		#E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_IGNORE_OVERBOOKED query which has
		yet to be closed.
	@see
		- XRCM_OpenQuery()
		- @ref Tuner_Booking_example1
		- @ref Tuner_Booking_example2 */

	E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_IGNORE_OVERBOOKED, /*!< @brief Returns all the recording jobs that are predicted to succeed within the
	time frame of the added job and overlap with it.
	The check is done within the time frame of the booked job, and therefore does not
	predict accurately which jobs would run, e.g. if a participating recording would
	fail due to other recordings that end prior to the beginning of the booked recording,
	it may still be considered as expected to succeed.
	The jobs returned by this query are sorted by start time, jobs that started
	earlier are returned first.
	If two jobs have the same start time then they are ordered according to
	priority rules presented in XT-T314. List is returned in
	descending order so that highest priority jobs are returned first.

	@note
		- This query type is applicable only for conflicts of type
		#E_XRCM_TYPE_TUNER_BOOKING.
		- Opening a query of this type is considered an error if the same
		conflict handle was previously used to open a
		#E_XRCM_QUERY_TYPE_BOOKING_RESOLUTION_IGNORE_OVERBOOKED query which has
		yet to be closed.
	@see
		- XRCM_OpenQuery()
		- @ref Tuner_Booking_example1
		- @ref Tuner_Booking_example2 */

	E_XRCM_QUERY_TYPE_BOOKING_SUFFICIENT_SET, /*!< @brief This query offers the lowest priority set of jobs that if deleted would
	resolve the booking conflict.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_TUNER_BOOKING. */

	E_XRCM_QUERY_TYPE_BOOKING_ALL_SUFFICIENT_SETS, /*!< @brief This query offers an enumeration of the job sets that if deleted would
	resolve the booking conflict.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_TUNER_BOOKING. */

	E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING, /*!< @brief This query is used with booking conflicts to return all the booked jobs that
	conflict with the added booking. It does not consider non-booked jobs, like live
	and playbacks.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_TUNER_BOOKING. */

	E_XRCM_QUERY_TYPE_WARNING_DISK_SPACE_SINGLE_OFFER, /*!< @brief This query applies to projects that handle disk space warnings.
	The query offers a single recording job for deletion.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_DISK_IMMEDIATE. */

    E_XRCM_QUERY_TYPE_QUOTA_FREE_FOR_SAVE_OFFER, /*!< @brief This query applies to projects that handle transfer of recording between
    quotas. The query offers a set of recording jobs for deletion which will
    free enough space on the target quota to the recording to be saved.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_DISK_SAVE. */

	E_XRCM_QUERY_TYPE_BOOKING_CONFLICTING_REMINDER, /*!< @brief This query applies to projects that check at reminder booking time
	whether the new booked job overlaps with a previously booked reminder.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_TUNER_BOOKING. */

	E_XRCM_QUERY_TYPE_MONITORING_MONITORED, /*!< @brief This query applies to projects with monitored jobs. The query returns
	the monitored job in a conflict where a monitored job is involved.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_TUNER_IMMEDIATE.
	@see @ref Tuner_Immediate_example1 */

	E_XRCM_QUERY_TYPE_MONITORING_AFFECTING, /*!< @brief This query applies to projects with monitored jobs. The query returns
	the affecting jobs - jobs that cause the monitored job to lose, and may
	be offered in resolution - in a conflict where a monitored job is involved.
	The order of the jobs returned by this query type is based on XT-T314 rules.
	The jobs are sorted in descending order so that higher priority jobs are
	returned first.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_TUNER_IMMEDIATE.
	@see @ref Tuner_Immediate_example1 */

	E_XRCM_QUERY_TYPE_MONITORING_DEPENDENT, /*!< @brief This query applies to projects with monitored jobs. The query returns
	additional jobs that will be cancelled if the monitored job will lose,
	e.g. recordings that share their tuner with a monitored live job.
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_TUNER_IMMEDIATE.
	@see @ref Tuner_Immediate_example1 */

	E_XRCM_QUERY_TYPE_INITIATING_JOBS, /*!< @brief This query provides a set containing jobs which initiated the conflict.
	This has a different meaning in different projects and different conflicts.
	@note This query type is applicable for all conflict types. */

    E_XRCM_QUERY_TYPE_MONITORING_TUNE_OPTIONS, /*!< @brief This query applies to projects with monitored jobs. The query returns
    the affecting jobs which their channel is recommended for tuning
	@note This query type is applicable only for conflicts of type
	#E_XRCM_TYPE_TUNER_IMMEDIATE.
	@see @ref Tuner_Immediate_example1 */

	E_XRCM_QUERY_TYPE_LAST

} XRCM_QUERY_TYPE;

/** @brief Predefined jobs queries. This type of queries is not conflict-related. */
typedef enum _XRCM_SEARCH_TYPE
{
	E_XRCM_SEARCH_TYPE_UNDEF = 0,

	E_XRCM_SEARCH_TYPE_RECORDING_BY_PROG_ID,  /*!< @brief Find a job of type recording by its program id */

	E_XRCM_SEARCH_TYPE_HIGH_PRIORITY_FG_BY_DESTINATION,  /*!< @brief Find the FG recording job with the highest priority that is linked to a
															certain destination */
	E_XRCM_SEARCH_TYPE_LAST

} XRCM_SEARCH_TYPE;


/** @brief Additional information provided when performing a job query */
typedef union _XRCM_SEARCH_INFO{
	XPROGRAM_ID		program_id; /*!< @brief Used when the type is #E_XRCM_SEARCH_TYPE_RECORDING_BY_PROG_ID */
	XLOCATOR		destination; /*!< @brief Used when the type is #E_XRCM_SEARCH_TYPE_HIGH_PRIORITY_FG_BY_DESTINATION */
} XRCM_SEARCH_INFO;


#define XRCM_MAX_TUNE_OPTIONS	(2)  /*!< @brief Maximum number of tuning options in 2SR projects */

/***************************** generic ***************************************/

/** @brief Handle of an RCM conflict */
typedef XULONG XRCM_CONFLICT_HANDLE;
#define XRCM_CONFLICT_HANDLE_ILLEGAL	(0) /*!< @brief Illegal handle of an RCM conflict */

/** @brief Handle of an RCM job */
typedef XULONG XRCM_JOB_HANDLE;
#define XRCM_JOB_HANDLE_ILLEGAL			(0) /*!< @brief Illegal handle of an RCM job */


/** @brief Handle of an RCM conflict query. Conflict queries allow iteration over
query sets and over the jobs within the query sets */
typedef XULONG XRCM_QUERY_HANDLE;
#define XRCM_QUERY_HANDLE_ILLEGAL		(0) /*!< @brief Illegal RCM query handle */


/** @brief Handle of an RCM conflict session between a conflict resolver and the RCM */
typedef XULONG XRCM_SESSION_HANDLE;
#define XRCM_SESSION_HANDLE_ILLEGAL		(0) /*!< @brief Illegal RCM session handle */


/** @brief XRCM conflict types */
typedef enum _XRCM_CONFLICT_TYPE
{
	E_XRCM_TYPE_UNDEF = 0,

	E_XRCM_TYPE_TUNER_IMMEDIATE, /*!< @brief A conflict that involves jobs that require a tuner immediately, or such
	conflict is expected within a short period and involves a monitored job
	(see also #F_XPVR_LIVE_STRATEGY_MONITOR) that is expected to lose it's
	tuner in that conflict. */

	E_XRCM_TYPE_TUNER_BOOKING, /*!< @brief A conflict that is created when a job cannot receive (or cannot
	receive without affecting other previously booked jobs) a tuner for its
	entire duration. @n
	@note This type of conflict is always created by the user */

    E_XRCM_TYPE_DISK_IMMEDIATE, /*!< @brief A conflict that involves jobs that are currently recording or have been
	recorded to the disk. The conflict arises when the disk is about to be
	used up. */

	E_XRCM_TYPE_DISK_BOOKING, /*!< @brief A conflict that is created when there is not enough disk space to allow
	the booking of a new job. @n
	@note This type of conflict is always created by the user */

    E_XRCM_TYPE_DISK_SAVE, /*!< @brief A conflict that checks whether an event from the network quota can be moved
	to the user quota. A conflict arises if the action is prohibited because
	of lack of user quota space. */

    E_XRCM_TYPE_TUNER_IMMEDIATE_RECORDING, /*!< @brief A conflict that checks whether a recording of child event in iAPP will be conlicted. */

	E_XRCM_TYPE_LAST	 /* dummy - last enum value */
} XRCM_CONFLICT_TYPE;


/** @brief This information is used by the caller as an _in_ parameter to identify a
conflict when calling XRCM_GetConflictHandle(). It is also used as an
_out_ parameter when retrieving conflict information when calling
XRCM_GetConflictInfo(). */
typedef	struct _XRCM_CONFLICT_INFO
{
	XRCM_CONFLICT_TYPE					conflict_type; /*!< @brief Specifies conflict type */
    XRCM_CONFLICT_SPECIFIC_INFO         specific_info; /*!< @brief Specific info set according to conflict type */
    XRCM_CONFLICT_ADDITIONAL_INFO       additional_info; /*!< @brief Additional info set according to conflict type */

} XRCM_CONFLICT_INFO;


/** @brief This struct is intended to be passed as an _in_out_ parameters for functions that
allow iteration over queries that generate sets of jobs */
typedef struct _XRCM_JOB_SET
{
	XRCM_JOB_HANDLE	*p_jobs /* \XRPC SIZECONST(20) */ ; /*!< @brief Pointer to an array of jobs to be filled by the called function {SIZECONST(20)} */

	int						max_jobs; /*!< @brief Size of the array pointed to by p_jobs - to be filled by the caller.
	It is legal to set this value to 0, in order to only advance a set (see
	comments on XRCM_QueryGetNextSets()*/

	int						actual_num_jobs; /*!< @brief Number of jobs placed in the array - to be filled by the called function */

	XBOOL                   is_all; /*!< @brief Boolean denoting whether enough space was given for all the jobs that
	meet the query definition. #XTRUE if enough space was allocated, #XFALSE otherwise */

} XRCM_JOB_SET;


/** @brief This enum specifies possible actions that can be performed on jobs in
a conflict resolution. @see XRCM_UpdateResolution() */
typedef enum _XRCM_RESOLUTION_ACTION
{
	E_XRCM_RES_ACTION_UNDEF = 0,

	E_XRCM_RES_ACTION_CANCEL, /*!< @brief Signal that the job should be added to the list of candidates
	for cancellation */

	E_XRCM_RES_ACTION_RESTORE, /*!< @brief Signal that the job should be removed from the list of candidates
	for cancellation */

	E_XRCM_RES_ACTION_LAST
} XRCM_RESOLUTION_ACTION;


/** @brief This enum is used as a parameter in the structure #XRCM_CANCEL_INFO to
provide information regarding the cancellation circumstances */
typedef enum _XRCM_CANCEL_OPTIONS
{
	E_XRCM_CANCEL_OPTIONS_UNDEF = 0,

	E_XRCM_CANCEL_OPTIONS_TIMEOUT, /*!< @brief Signal that the cancellation is a result of timeout */

	E_XRCM_CANCEL_OPTIONS_USER, /*!< @brief Signal that the cancellation is a result of user decision */

	E_XRCM_CANCEL_OPTIONS_LAST
} XRCM_CANCEL_OPTIONS;


/** @brief Instruct the RCM what action to take when cancelling a job in the process
of resolving a conflict. */
typedef enum _XRCM_CANCEL_INFO_TYPE
{
	E_XRCM_CANCEL_INFO_TYPE_UNDEF = 0x0,

	E_XRCM_CANCEL_INFO_TYPE_DEFAULT, /*!< @brief Let RCM decide what to do. */

	E_XRCM_CANCEL_INFO_TYPE_LAST
} XRCM_CANCEL_INFO_TYPE;


/** @brief Used by the client (resolver of a conflict) as a directive saying what
to do with a job that is cancelled in the process of conflict resolution */
typedef struct _XRCM_CANCEL_INFO
{
	XRCM_CANCEL_INFO_TYPE		info_type; /*!< @brief Type of action to take when
										   cancelling the job */
	XRCM_CANCEL_OPTIONS			cancel_options; /*!< @brief	Cancellation circumstances -
												time out, user selection etc. */
	/** @brief Any additional information regarding the action to perform */
	union info_
	{
		int		reserved; /*!< @brief Reserved */
	}	info;
} XRCM_CANCEL_INFO;


/** @brief Data used for querying jobs of certain characteristics within the RCM */
typedef struct _XRCM_JOB_SEARCH_DATA
{
	XRCM_SEARCH_TYPE	type; /*!< @brief Job query type */
	XRCM_SEARCH_INFO	info; /*!< @brief Additional job query information */
} XRCM_JOB_SEARCH_DATA;


/** @brief Describes the possible tuning option methods for the EPG */
typedef enum _E_XRCM_TUNE_OPTION_STATE
{
	E_XRCM_TUNE_OPTION_RESULT_UNDEF = 0,

	E_XRCM_TUNE_OPTION_STATE_NO_OPTION, /*!< @brief There is no channel to tune to, e.g. all tuners are used by non-sharable recordings. */

	E_XRCM_TUNE_OPTION_STATE_SPECIFIC_OPTIONS, /*!< @brief There is at least one option, but it is specific, e.g. because there is a need to
	share resources with an active recording. */

	E_XRCM_TUNE_OPTION_STATE_ANY, /*!< @brief EPG may tune to any channel, e.g. there is a free tuner, or live has higher priority than
	some current activity using a tuner. */

	E_XRCM_TUNE_OPTION_RESULT_LAST
} E_XRCM_TUNE_OPTION_STATE;

/** @brief Describes the possible tuning options for the EPG */
typedef struct _XRCM_TUNE_OPTIONS{

	XLOCATOR					tune_options_list[XRCM_MAX_TUNE_OPTIONS]; /*!< @brief Array of possible tuning options */

	int							tune_options_num; /*!< @brief Number of options in the list */

	E_XRCM_TUNE_OPTION_STATE	state; /*!< @brief The possible tuning option method */
} XRCM_TUNE_OPTIONS;

/* @} */

/*****************************************************************************/
/* XDEVICEMAN definitions section */

/** @addtogroup x37_deviceman */
/* @{ */

/* Deviceman definitions */

#define XDEVICEMAN_MAX_CLIENT_NAME_LENGTH 16  /*!< @brief Maximum size of client name (including null terminator)  */

/** @brief Deviceman client handle */
typedef XULONG  DEVICEMAN_CLIENT_HANDLE;

#define DEVICEMAN_CLIENT_HANDLE_INVALID		(0xFFFFFFFF)		/*!< @brief  an invalid client handle */



/** @brief Devices enumeration */
typedef enum DEVICEMAN_DEVICE_
{
	E_DEVICEMAN_DEVICE_UNDEF = 0, /*!< @brief undefined device */

	E_DEVICEMAN_DEVICE_ALL, /*!< @brief device id to refer to all devices - must be the first enum value */

	E_DEVICEMAN_DEVICE_DISK1,  /*!< @brief disk 1 */

	E_DEVICEMAN_DEVICE_LAST /*!< @brief enum last value */
} DEVICEMAN_DEVICE;

/** @brief Device power states*/
typedef enum DEVICEMAN_POWER_STATE_
{
	E_DEVICEMAN_POWER_STATE_UNDEF = 0, /*!< @brief device not connected or not initialized */

	E_DEVICEMAN_POWER_STATE_ON,  /*!< @brief device power is on - it can be accessed */
	E_DEVICEMAN_POWER_STATE_OFF,  /*!< @brief device power is off - it can NOT be accessed */
	E_DEVICEMAN_POWER_STATE_TURNING_ON,  /*!< @brief device power is turning on but its not on yet - it can NOT be accessed */
	E_DEVICEMAN_POWER_STATE_TURNING_OFF,  /*!< @brief device power is turning off - it can NOT be accessed */

	E_DEVICEMAN_POWER_STATE_LAST /*!< @brief enum last value */
} DEVICEMAN_POWER_STATE;
/* @} */

/*****************************************************************************/
/* XUTIL definitions section */
/** @addtogroup x37_util  */
/* @{ */

#define XUTIL_DISK_TEST_MAX_DATA_LEN    (64) /*!< @brief Maximum length of the data passed to the XUTIL_DISK_ExecuteTest() function. */

#define XUTIL_DRIVE_NAME_MAX_LEN	(2)  /*!< @brief Maximum length of disk name (drive_id) passed to the XUTIL_DISK_ExecuteTest() function.  */

#define XUTIL_MAX_FATAL_ERROR_STATUS 	(3)  /*!< @brief Maximum length of fatal error data passed from the XUTIL_GetFatalErrorStatus() function.  */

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
			        _in_ XUCHAR *cat_name                            /* \XRPC IN SIZENULL SIZECONST(256) */ );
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
    @param[in] index             The index of the item in this catalog handle.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_GetIndex()
*/
PUBFUNC XSTATUS XCATALOG_GetItem( _in_  XCATHANDLE     cat_handle,
                                 _out_ XPROGHANDLE *pProg_handle                 /* \XRPC OUT */ ,
                                 _in_  XULONG         index);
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
/** @brief Adds a new IPVOD item to the supplied catalog handle.
    @param[in] cat_handle			The handle for the catalog. {HANDLE}
    @param[out] pProg_handle			Pointer to the handle for the new item.
    @param[in] pIp_vod_loc			Pointer to an identifier for the event within the IPVOD server.
    @param[in] pBooking_params		Pointer to IPVOD booking parameters.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value	if an error occurred.
    @see XCATALOG_FinishProcess(), XCATALOG_FinishProcessAll()

 	The new item is added as a temporary item until XCATALOG_FinishProcess() is called.

    @note These function parameters are mandatory for XTV Services functionality, and the EPG may call XCATALOG_FinishProcess()
 		  immediately after this call. However, we recommend that any properties set by the booking client at booking time
 		  be set prior to calling XCATALOG_FinishProcess().
*/
PUBFUNC XSTATUS XCATALOG_AddIpVodItem (
	   _in_  XCATHANDLE			cat_handle,
	   _out_ XPROGHANDLE		*pProg_handle		/* \XRPC OUT */,
	   _in_  XLOCATOR_IP_VOD    *pIp_vod_loc		/* \XRPC IN */ ,
	   _in_  XIPVOD_BOOKING_PARAMS *pBooking_params /* \XRPC IN */);
/*==========================================================================*/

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
/** @brief Retrieves an array of program handles whose IPVOD locator matches the given IPVOD locator.
  	 @param[in] cat_handle			The handle for the catalog. {HANDLE}
	 @param[in] pIp_vod_loc			Pointer to the IPVOD locator to find.
	 @param[out] pNum_items_found	Number of handles found, which shall not exceed #XCATALOG_MAX_SAME_IPVOD_LOC_ITEMS.
	 @param[out] pProg_handle		Pointer to the search results array, which contains program handles of entries that matches the criteria. {SIZEPARAM(pNum_items_found) SIZECONST(XCATALOG_MAX_SAME_IPVOD_LOC_ITEMS)}
	 								@note The array is allocated by the caller, and its size must be at least #XCATALOG_MAX_SAME_IPVOD_LOC_ITEMS.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value	if an error occurred.
    @see  XCATALOG_FindByRefAll()
*/
PUBFUNC XSTATUS XCATALOG_FindByIpVodLoc(
	_in_  XCATHANDLE		cat_handle,
	_in_  XLOCATOR_IP_VOD	*pIp_vod_loc			/* \XRPC IN */ ,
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
  		XCATALOG_SetPropNumber()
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
  		XCATALOG_SetPropString()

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
 		XCATALOG_SetPropString()
*/
XSTATUS XCATALOG_SetPropBool (
	   		_in_  XCATHANDLE     cat_handle,
			_in_  XPROGHANDLE prog_handle,
			_in_  XCATALOG_PROP prop_num,
   			_in_  XBOOL          val);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a data property for the specified program.
    @param[in] cat_handle    The handle for the catalog   {HANDLE}
    @param[in] prog_handle   The handle for the program
    @param[in] prop_num      The property to get.
    @param[in,out] pData     The current data for that property.
          				The length field of the XDATA* parameter that is passed in by the caller is the available space for data as
 						allocated by the caller and should not exceed the maximum length of the property.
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
  		XCATALOG_GetPropNumber()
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
  		XCATALOG_GetPropString()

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
  		XCATALOG_GetPropString()
*/
XSTATUS XCATALOG_GetPropBool (
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_in_  XCATALOG_PROP prop_num,
		_out_ XBOOL          *pVal                                          /* \XRPC OUT */ );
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
    @param[in] index         The index of the skip point.
    @param[out] pDuration    The offset of the skip point in the file
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_SkipPointGet(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XULONG         index,
            _out_ XDURATION     *pDuration                                     /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Removes a skip point for the specified program.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   The handle for the item.
    @param[in] index         The index of the skip point to remove.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XCATALOG_SkipPointAdd()
*/
PUBFUNC XSTATUS XCATALOG_SkipPointRemove(_in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XULONG         index);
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
/* @} */


/*********************************************************************/
/* XRCM functions section */

/** @addtogroup x37_rcm */
/* @{ */

/*===========================================================================*/
/** @brief Returns handles for jobs according to the provided search data.
    @param[in] p_search_data  Data that composes a query, including a predefined
	  query type and some data.
    @param[in] p_job_set  The set of jobs that matches the query. The user must initialize
	  				the 'max_jobs' field of p_job_set, according to its
					anticipation of that query.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XRCM_FindJobs(
				_in_	XRCM_JOB_SEARCH_DATA	    *p_search_data                    /* \XRPC IN */ ,
                _out_   XRCM_JOB_SET                *p_job_set                        /* \XRPC OUT */);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Allows EPG to check to which channels (or possibly other sources)
  		it can tune without conflicts.
    @param[in] p_dest Destination where the source will be displayed
	@param[out] p_tune_options Request result, listing available options and
	  stating if there are any restrictions
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XRCM_GetTuneOptions(
					_in_	XLOCATOR 	*p_dest                                /* \XRPC IN */ ,
                    _out_   XRCM_TUNE_OPTIONS   *p_tune_options                /* \XRPC OUT */  );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Retrieves the program ID of a job that represents a catalog
  				entry .
    @param[in] job_handle  The job on which query is performed.
    @param[out] p_prog_id  The program ID corresponding to the specified job.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XRCM_GetCatalogItemProgId(
					_in_		XRCM_JOB_HANDLE			job_handle,
					_out_		XPROGRAM_ID			*p_prog_id                          /* \XRPC OUT  */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Acquires a handle to a conflict, and determines if a conflict exits.
    @param[in] p_info  Information used to create or locate the conflict.
    @param[in] client  Client who requests the handle. Other clients may receive the
	  				same handle
    @param[out] p_conflict_handle  The handle to the conflict. If conflict does not exist
	  				then #XRCM_CONFLICT_HANDLE_ILLEGAL is returned.
    @param[out] p_exists  Boolean indicating whether a conflict exists.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_ReleaseConflictHandle()

 	In case a handle was allocated,
  	it is the responsibility of the caller to release the handle by calling
  	XRCM_ReleaseConflictHandle().
*/
PUBFUNC XSTATUS XRCM_GetConflictHandle(
					_in_	XRCM_CONFLICT_INFO		*p_info                                 /* \XRPC IN */,
					_in_	XCLIENT_ID					client,
					_out_	XRCM_CONFLICT_HANDLE		*p_conflict_handle                      /* \XRPC OUT */ ,
					_out_	XBOOL				*p_exists                               /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Returns information about an open conflict.
    @param[in] conflict_handle  Handle to the conflict.
    @param[out] p_info  Information describing the conflict.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XRCM_GetConflictInfo(
					_in_	XRCM_CONFLICT_HANDLE		conflict_handle,
					_out_	XRCM_CONFLICT_INFO		*p_info                                        /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Releases the conflict handle when it is no longer needed.
    @param[in] conflict_handle  The handle to be released
    @param[in] client  Client who releases the handle. The client must have acquired
	  				the handle beforehand either through XRCM_GetConflictHandle() or by receiving
	  				a notification about that conflict.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_GetConflictHandle()

	All sessions must be closed before making this call.
*/
PUBFUNC XSTATUS XRCM_ReleaseConflictHandle(
					_in_	XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_	XCLIENT_ID					client);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Checks whether a conflict still exists.
    @param[in] conflict_handle 	The handle to the conflict to be checked.
    @param[out] p_is_resolved		TRUE if the conflict is resolved, FALSE if it still exists.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

  	The check is not done in the 'session level', but rather on the conflict itself.
  	If a conflict does not exist in the first place, and therefore a handle
  	cannot be acquired, the check is satisfied by failing to acquire a handle.
*/
PUBFUNC XSTATUS XRCM_IsResolved(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_out_		XBOOL				*p_is_resolved                                /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Begins a conflict session with RCM.
    @param[in] conflict_handle  The handle of the conflict to which the session belongs.
    @param[in] client  The client (resolver) to whom the session belongs. The client
	  				must have acquired the conflict handle beforehand either by calling
	  				XRCM_GetConflictHandle() or by receiving a message about that conflict.
    @param[out] p_session  The handle to the session.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_EndConflictSession()

 	Multiple sessions may exist
  	simultaneously. Each session has only one resolution, which is accessed using
  	the session handle.
*/
PUBFUNC XSTATUS XRCM_BeginConflictSession(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XCLIENT_ID					client,
					_out_		XRCM_SESSION_HANDLE		*p_session                               /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Ends a conflict session with the RCM.
  	@param[in] conflict_handle  The handle of the conflict to which the session belongs.
	@param[in] client  The client (resolver) to whom the session belongs.
    @param[in] session The handle of the session to end. The client
	  				must have acquired the session handle beforehand by calling
	  				XRCM_BeginConflictSession()
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_BeginConflictSession()

 	All of the conflict
    queries opened by this session should be closed before calling this function.
*/
PUBFUNC XSTATUS XRCM_EndConflictSession(
					_in_		XRCM_CONFLICT_HANDLE			conflict_handle,
					_in_		XCLIENT_ID					client,
					_in_		XRCM_SESSION_HANDLE				session);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Opens a conflict-related query. The query is created and managed internally.
  	@param[in] conflict_handle  The conflict to which the session belongs.
    @param[in] session_handle  The handle of the session.
    @param[in] query_type  A project-specific query type.
	@param[in] consider_resolution  Boolean denoting whether to take the current resolution into consideration.
    @param[in] p_query_handle  The handle to the query results. This handle is used as an
	  					iterator over the sets and jobs within the sets.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_CloseQuery()

	The result of
  	the query is a set of sets of jobs (i.e. a 2-dimensional matrix).
  	Naturally, the number of sets may be, and in most simple cases will be, 1. @n@n

	This function allows bi-directional iteration over these sets, as well as
 	bi-directional iteration over jobs within the active set.
  	The fact that it is managed internally allows (according to policy)
  	the result of the query to change dynamically.
  	The reason for separating the query from the conflict (or session), is that although one
  	conflict may have different views, it needs to be resolved as a single conflict. @n@n
	For example, a booking conflict may be resolved by suggesting a single set
  	to the viewer, or by showing all of the events that create the conflict, or by
  	suggesting multiple sets. Yet it is a single conflict.
*/
PUBFUNC XSTATUS XRCM_OpenQuery(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XRCM_SESSION_HANDLE			session_handle,
					_in_		XRCM_QUERY_TYPE				query_type,
					_in_		XBOOL						consider_resolution,
					_out_		XRCM_QUERY_HANDLE		*p_query_handle                                /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Frees the handle and resources related to this query.
  	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which this query relates.
    @param[in] query_handle  The query to close.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_OpenQuery()
*/
PUBFUNC XSTATUS XRCM_CloseQuery(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XRCM_SESSION_HANDLE			session_handle,
					_in_		XRCM_QUERY_HANDLE			query_handle);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Retrieve the next n jobs (as defined in #XRCM_JOB_SET) from the
  	current set pointed by 'query_handle'.
  	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which the query relates.
    @param[in] query_handle  The handle of a specific query.
    @param[out] p_jobs  see definition of #XRCM_JOB_SET
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_QueryGetNextSets(), XRCM_QueryGetPrevJobs()
*/
PUBFUNC XSTATUS XRCM_QueryGetNextJobs(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XRCM_SESSION_HANDLE			session_handle,
					_in_		XRCM_QUERY_HANDLE			query_handle,
					_in_out_	XRCM_JOB_SET			*p_jobs                                /* \XRPC IN OUT */);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Gets the next n sets (and a defined maximum number of jobs for each of them).
  	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which the query relates.
    @param[in] query_handle  The handle to the query results.
    @param[in] max_sets  The maximum number of sets to return.
    @param[in,out] p_jobs  The buffers for returning the sets.
    @param[out] p_num_sets  The actual number of sets returned.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_QueryGetNextJobs(), XRCM_QueryGetPrevSets()

	It is possible to advance to the next set by setting
  	max_sets to 1, and then setting the value of max_jobs to 0 inside the set.
*/
PUBFUNC XSTATUS XRCM_QueryGetNextSets(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XRCM_SESSION_HANDLE			session_handle,
					_in_		XRCM_QUERY_HANDLE			query_handle,
					_in_		int							max_sets,
					_in_out_	XRCM_JOB_SET			p_jobs[]                          /* \XRPC IN OUT */ ,
					_out_		int				*p_num_sets                       /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Retrieves the previous n jobs (as defined in #XRCM_JOB_SET) from the
  	current set pointed by 'query_handle'.
  	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which the query relates.
    @param[in] query_handle  The handle of a specific query.
    @param[out] p_jobs  see definition of #XRCM_JOB_SET
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_QueryGetNextJobs(), XRCM_QueryGetPrevSets()
*/
PUBFUNC XSTATUS XRCM_QueryGetPrevJobs(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XRCM_SESSION_HANDLE			session_handle,
					_in_		XRCM_QUERY_HANDLE			query_handle,
					_in_out_	XRCM_JOB_SET			*p_jobs                                 /* \XRPC IN OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Gets the previous n sets (and a defined maximum number of jobs for each of them).
   	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which the query relates.
    @param[in] query_handle  The handle to the query results.
    @param[in] max_sets  The maximum number of sets to return.
    @param[in,out] p_jobs  The buffers for returning the sets.
    @param[out] p_num_sets  The actual number of sets returned.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XRCM_QueryGetPrevJobs(), XRCM_QueryGetNextSets()

 	It is possible to advance to the previous set by setting
  	max_sets to 1, and then setting the value of max_jobs to 0 inside the set.
*/
PUBFUNC XSTATUS XRCM_QueryGetPrevSets(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XRCM_SESSION_HANDLE			session_handle,
					_in_		XRCM_QUERY_HANDLE			query_handle,
					_in_		int							max_sets,
					_in_out_	XRCM_JOB_SET			p_jobs[]                                    /* \XRPC IN OUT */ ,
					_out_		int				*p_num_sets                                 /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Returns the number of sets in the query.
  	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which the query relates.
    @param[in] query_handle  The handle to the query results.
    @param[in] p_num_sets  The number of sets in the query.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	XRCM_QueryGetNumSets(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XRCM_SESSION_HANDLE			session_handle,
					_in_		XRCM_QUERY_HANDLE			query_handle,
					_out_		int				*p_num_sets                                /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Returns the number of jobs in a set.
  	@param[in] conflict_handle  The conflict to which the session belongs.
	@param[in] session_handle  The session to which the query relates.
    @param[in] query_handle  The handle to the query results.
    @param[in] set_index  0-based index of the set.
    @param[out] p_num_jobs  The returned value. Only valid if #XSTATUS_OK is returned
    @return #XSTATUS_OK             Upon successful completion (i.e. handle is valid and index exists).
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS	XRCM_QueryGetNumJobs(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XRCM_SESSION_HANDLE			session_handle,
					_in_		XRCM_QUERY_HANDLE			query_handle,
					_in_		int							set_index,
					_out_		int				*p_num_jobs                                  /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Updates the dynamic resolution of the session.
    See also XRCM_SetSessionResolver() for a possible precondition.
  	@param[in] conflict_handle  The conflict to which the session belongs.
    @param[in] session_handle  The session for which to update the resolution.
    @param[in] job  The job for which to perform the update action.
    @param[in] action  See definition of #XRCM_RESOLUTION_ACTION
    @param[in] p_info  See definition of #XRCM_CANCEL_INFO
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XRCM_UpdateResolution(
					_in_		XRCM_CONFLICT_HANDLE	conflict_handle,
					_in_		XRCM_SESSION_HANDLE		session_handle,
					_in_		XRCM_JOB_HANDLE			job,
					_in_		XRCM_RESOLUTION_ACTION	action,
					_in_		XRCM_CANCEL_INFO		*p_info                                 /* \XRPC IN */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Empties the resolution set by canceling all the operations done on the resolution until this time.
  	@param[in] conflict_handle  The conflict to which the session belongs.
    @param[in] session_handle  The session for which to reset the resolution.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XRCM_ResetResolution(
					_in_		XRCM_CONFLICT_HANDLE	conflict_handle,
					_in_		XRCM_SESSION_HANDLE		session_handle);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Commits the resolution. All the cancelled jobs are cancelled
  				with the appropriate action type.
  	@param[in] conflict_handle  The conflict to which the session belongs.
    @param[in] session_handle  The session for which to commit the resolution.
    @param[in] only_if_resolved  The commit will be executed only if the resolution
	  						resolves the conflict.
    @param[out] is_resolved  TRUE if the resolution resolved the conflict, FALSE
	  					otherwise.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XRCM_CommitResolution(
					_in_		XRCM_CONFLICT_HANDLE	conflict_handle,
					_in_		XRCM_SESSION_HANDLE		session_handle,
					_in_		XBOOL					only_if_resolved,
					_out_		XBOOL			*is_resolved                                /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Returns whether the resolution - if committed - would resolve the conflict.
  	@param[in] conflict_handle  The conflict to which the session belongs.
    @param[in] session_handle  The session for which to test the resolution.
    @param[out] is_resolved  Indicates whether the resolution resolves the conflict.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XRCM_TestResolution(
					_in_		XRCM_CONFLICT_HANDLE		conflict_handle,
					_in_		XRCM_SESSION_HANDLE			session_handle,
					_out_		XBOOL				*is_resolved                                 /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Check whether a job was cancelled in a conflict resolution.
    @param[in] conflict_handle  The conflict to which the session belongs
    @param[in] session_handle  The session in which resolution was created
    @param[in] job  Job to check whether it was cancelled in resolution
    @param[out] p_is_cancelled  See description.
    @return #XSTATUS_OK   Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	p_is_cancelled is XTRUE if given job handle was cancelled in resolution,
	i.e. 'job' was previously cancelled by calling XRCM_UpdateResolution() and was not restored since.
	Otherwise p_is_cancelled is XFALSE.
*/
PUBFUNC XSTATUS XRCM_ResolutionIsJobCancelled(
	_in_		XRCM_CONFLICT_HANDLE	conflict_handle,
	_in_		XRCM_SESSION_HANDLE	session_handle,
	_in_		XRCM_JOB_HANDLE		job,
	_out_	XBOOL				*p_is_cancelled                                /* \XRPC OUT */ );
/*============================================================================*/


/* @} */


/*****************************************************************************/
/* XSETUP functions section */

/** @addtogroup x37_setup */
/* @{ */


/*===========================================================================*/
/** @brief Sets the preferred audio languages.
    @param[in,out] pLangs  The preferred language codes (in the middleware standard).
        The length field of the #XDATA* parameter that is passed in is the length of *data.
        The API passes back the length of the data that has been stored.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetFavoriteAudioLanguage(), XSETUP_SetFavoriteSubtitleLanguage(),
  	  XSETUP_SetClosedCaptions(), XSETUP_SetShowRedundantSubtitle()
*/
PUBFUNC XSTATUS XSETUP_SetFavoriteAudioLanguage (_in_out_ XDATA *pLangs             /* \XRPC IN OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the preferred audio languages.
    @param[in,out] pLangs  The preferred language codes (according to the middleware standard).
        The length field of the #XDATA* parameter that is passed in is the maximum available space for data.
        The API passes back the length of the data loaded into pLangs->data.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetFavoriteAudioLanguage(), XSETUP_GetFavoriteSubtitleLanguage(),
  	  XSETUP_GetClosedCaptions(), XSETUP_GetShowRedundantSubtitle()
*/
PUBFUNC XSTATUS XSETUP_GetFavoriteAudioLanguage (_in_out_ XDATA *pLangs             /* \XRPC IN OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the preferred subtitle languages.
    @param[in,out] pLangs  The preferred language codes (in the middleware standard).
        The length field of the #XDATA* parameter that is passed in is the length of *data.
        The API passes back the length of the data that has been stored.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetFavoriteSubtitleLanguage(), XSETUP_SetFavoriteAudioLanguage()
  	  XSETUP_SetClosedCaptions(), XSETUP_SetShowRedundantSubtitle()
*/
PUBFUNC XSTATUS XSETUP_SetFavoriteSubtitleLanguage (_in_out_ XDATA *pLangs           /* \XRPC IN OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the preferred subtitle languages.
    @param[in,out] pLangs  The preferred language codes (in the middleware standard).
        The length field of the #XDATA* parameter that is passed in is the maximum available space for data.
        The API passes back the length of the data loaded into pLangs->data.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetFavoriteSubtitleLanguage(), XSETUP_GetFavoriteAudioLanguage(),
  	  XSETUP_GetClosedCaptions(), XSETUP_GetShowRedundantSubtitle()
*/
PUBFUNC XSTATUS XSETUP_GetFavoriteSubtitleLanguage (_in_out_ XDATA *pLangs          /* \XRPC IN OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets closed captions for the system.
    @param[in] on Determines whether closed captions are on.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetClosedCaptions(), XSETUP_SetFavoriteAudioLanguage()
  	  XSETUP_SetFavoriteSubtitleLanguage(), XSETUP_SetShowRedundantSubtitle()
*/
PUBFUNC XSTATUS XSETUP_SetClosedCaptions( _in_ XBOOL on );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns if closed captions are set for the system.
    @param[out] pOn  Indicates whether closed captions are on.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetClosedCaptions(), XSETUP_GetFavoriteAudioLanguage(),
  	  XSETUP_GetFavoriteSubtitleLanguage(), XSETUP_GetShowRedundantSubtitle()
*/
PUBFUNC XSTATUS XSETUP_GetClosedCaptions (_out_  XBOOL *pOn                      /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets whether subtitles of the same language as the
                audio language will be shown.
    @param[in] show  Determines whether redundant subtitles will be shown.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetShowRedundantSubtitle(), XSETUP_SetFavoriteAudioLanguage()
  	  XSETUP_SetFavoriteSubtitleLanguage(), XSETUP_SetClosedCaptions()
*/
PUBFUNC XSTATUS XSETUP_SetShowRedundantSubtitle( _in_ XBOOL show );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns whether subtitles of the same language as the
                audio language will be shown.
    @param[out] pShow  Indicates whether redundant subtitles will be shown.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetShowRedundantSubtitle(), XSETUP_GetFavoriteAudioLanguage(),
  	  XSETUP_GetFavoriteSubtitleLanguage(), XSETUP_GetClosedCaptions()
*/
PUBFUNC XSTATUS XSETUP_GetShowRedundantSubtitle ( _out_ XBOOL *pShow                /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the time before the start of an event that XTV Services
                should send a reminder notification to the application.
    @param[in] duration  The time difference between the notification and the event.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetTimeBeforeReminder()
*/
PUBFUNC XSTATUS XSETUP_SetTimeBeforeReminder ( _in_ XDURATION duration );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the time before the start of an event start that XTV Services
                should send a reminder notification to the application.
    @param[out] pDuration  The time difference between the notification and the event.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetTimeBeforeReminder()
*/
PUBFUNC XSTATUS XSETUP_GetTimeBeforeReminder ( _out_ XDURATION *pDuration              /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the lower limit of disk free space at which XTV Services
 				should send immediate disk conflict notifications.
    @param[in] duration  The lower limit free space on the disk (in seconds).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetDiskSizeLimit()
*/
PUBFUNC XSTATUS XSETUP_SetDiskSizeLimit ( _in_ XDURATION duration );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the lower limit of disk free space at which XTV Services
 				should send immediate disk conflict notifications.
    @param[out] pDuration  The lower limit free space on the disk (in seconds).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetDiskSizeLimit()
*/
PUBFUNC XSTATUS XSETUP_GetDiskSizeLimit ( _out_ XDURATION *pDuration                   /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the default average bitrate.
    @param[in] bitrate  The default average bitrate (in bits per second).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetDefaultAverageBitrate()
*/
PUBFUNC XSTATUS XSETUP_SetDefaultAverageBitrate ( _in_ XULONG bitrate );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the default average bitrate.
    @param[out] pBitrate  Pointer to the bitrate (in bits per second).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetDefaultAverageBitrate()
*/
PUBFUNC XSTATUS XSETUP_GetDefaultAverageBitrate ( _out_ XULONG *pBitrate              /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the maximum latency allowed for a recording.
    @param[in] duration  The allowed latency (in milliseconds).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetAllowedLatency()

 	Beyond this amount, the recording is considered a partial recording.
*/
PUBFUNC XSTATUS XSETUP_SetAllowedLatency ( _in_ XDURATION duration );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the maximum latency allowed for a recording.
    @param[out] pDuration  The allowed latency (in milliseconds).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetAllowedLatency()

 	Beyond this amount, the recording is considered a partial recording.
*/
PUBFUNC XSTATUS XSETUP_GetAllowedLatency ( _out_ XDURATION *pDuration                  /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the disk conflict application deletion mode.
    @param[in] mode  The deletion mode.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetDeletionMode()
*/
PUBFUNC XSTATUS XSETUP_SetDeletionMode ( _in_ XDEL_MODE mode);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the disk conflict application deletion mode.
    @param[out] pMode  The deletion mode.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetDeletionMode()
*/
PUBFUNC XSTATUS XSETUP_GetDeletionMode (_out_ XDEL_MODE *pMode                       /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the mode in which LEDs are displayed on the front panel.
    @param[in] mode  The display mode for the LEDs: NO LEDS (OFF), (ON), or (DEMO MODE) (see #XLED_MODE enum).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetLedMode()
*/
PUBFUNC XSTATUS XSETUP_SetLedMode (_in_ XLED_MODE mode);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the LED display mode.
    @param[out] pMode  The LED display mode.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetLedMode()
*/
PUBFUNC XSTATUS XSETUP_GetLedMode (_out_ XLED_MODE *pMode                             /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the last played item.
    @param[out] pProgId  The program ID of the last played back program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	XTV Services stores this data after every playback session with
 	the exception of "preview" play sessions. This data is stored per the entire STB,
	regardless of which application requested playback, or the
	destination of the playback.
*/
PUBFUNC XSTATUS XSETUP_GetLastPlayedProg (_out_ XPROGRAM_ID *pProgId                  /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the guard time to add at the end of a recording.
    @param[in] duration  The end guard time.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetEndRecordGuardTime(), XSETUP_SetStartRecordGuardTime()

    @note A default value of 2 minutes is used if guard time is not set.
  	      A setting of (-1) refers to automatic guard time mode.
*/
PUBFUNC XSTATUS XSETUP_SetEndRecordGuardTime (_in_ XDURATION duration);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the guard time to add at the end of a recording.
    @param[out] pDuration  The end guard time.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetEndRecordGuardTime(), XSETUP_GetStartRecordGuardTime()

	@note A setting of (-1) refers to automatic guard time mode.
*/
PUBFUNC XSTATUS XSETUP_GetEndRecordGuardTime (XDURATION *pDuration                 /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the guard time to add at the beginning of a recording.
    @param[in] duration  The start guard time.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetStartRecordGuardTime(), XSETUP_SetEndRecordGuardTime

	@note A default value of 2 minutes is used if guard time is not set.
  	      A setting of (-1) refers to automatic guard time mode.
*/
PUBFUNC XSTATUS XSETUP_SetStartRecordGuardTime (_in_ XDURATION duration);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the guard time to add at the beginning of a recording.
    @param[out] pDuration  The start guard time.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetStartRecordGuardTime(), XSETUP_GetEndRecordGuardTime

    @note A setting of (-1) refers to automatic guard time mode.
*/
PUBFUNC XSTATUS XSETUP_GetStartRecordGuardTime (_out_ XDURATION *pDuration              /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the grace period for PPV items.
    @param[in] duration  The grace period.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetGracePeriod()

    @note If the grace period is not set, the default grace period is 6 hours.
*/
PUBFUNC XSTATUS XSETUP_SetGracePeriod (_in_ XDURATION duration);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the grace period for PPV items.
    @param[out] pDuration  The grace period.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetGracePeriod()
*/
PUBFUNC XSTATUS XSETUP_GetGracePeriod (_out_ XDURATION *pDuration                    /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the maximum duration of the review buffer file.
    @param[in] duration  The maximum duration of the review buffer file.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetReviewBufferDuration()

    @note If review buffer limit is not set, the default duration is 30 minutes.
*/
PUBFUNC XSTATUS XSETUP_SetReviewBufferDuration (_in_ XDURATION duration);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the maximum duration of the review buffer file.
    @param[out] pDuration  The maximum duration of the review buffer file.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetReviewBufferDuration()
*/
PUBFUNC XSTATUS XSETUP_GetReviewBufferDuration (_out_ XDURATION *pDuration               /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the number of tuners currently available for XTV Services usage.
    @param[in] num_tuners  The number of available tuners .
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetNumAvailableTuners()
*/
PUBFUNC XSTATUS XSETUP_SetNumAvailableTuners (_in_ XULONG num_tuners);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the number of tuners currently available for XTV Services usage.
    @param[out] pNum_tuners  The number of available tuners.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetNumAvailableTuners()
*/
PUBFUNC XSTATUS XSETUP_GetNumAvailableTuners (_in_ XULONG *pNum_tuners                      /* \XRPC OUT */ );
/*==========================================================================*/
                                                                                            /* \XRPC_OFF */

/*===========================================================================*/
/** @brief Sets middleware-specific setup data.
    @param[in,out] pMWConfigData Middleware specific setup data.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetMWConfig()
*/
PUBFUNC XSTATUS XSETUP_SetMWConfig (_in_out_ XDATA *pMWConfigData                                /* \XRPC IN OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Retrieves middleware-specific setup data.
    @param[in,out] pMWConfigData The middleware-specific setup data.
        The length field of the #XDATA* parameter that is passed in is the maximum available space for data.
        This function passes back the length of the data loaded into pLangs->data.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetMWConfig()
*/
PUBFUNC XSTATUS XSETUP_GetMWConfig (_in_out_ XDATA *pMWConfigData                                /* \XRPC IN OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the current language of the EPG.
    @param[in] lang_index  The index of the current EPG language. The list of language indexes is maintained internally by the EPG
 					with the value '0' being the default language, 1, 2, etc… for other languages. The exact details are MW-specific
					and are set in the function XSETUP_SetMWConfig().
    @return #XSTATUS_OK   Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_GetFavoriteEPGLanguage(), XSETUP_SetMWConfig(),  #E_XCATALOG_PROP_EVENT_NAME_EXTENDED

	This settings may be relevant to various sort and filter functions that relate to event name.
*/
PUBFUNC XSTATUS XSETUP_SetFavoriteEPGLanguage (_in_ XUSHORT lang_index );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the current language of the EPG.
    @param[out] lang_index  The index of the current EPG language. The list of language indexes is maintained internally by the EPG
 					with the value '0' being the default language, 1, 2, etc… for other languages. The exact details are MW-specific
					and are set in the function XSETUP_SetMWConfig().
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XSETUP_SetFavoriteEPGLanguage(), XSETUP_SetMWConfig(), #E_XCATALOG_PROP_EVENT_NAME_EXTENDED

	This settings may be relevant to various sort and filter functions that relate to event name.
*/
PUBFUNC XSTATUS XSETUP_GetFavoriteEPGLanguage (_out_ XUSHORT *lang_index         /* \XRPC OUT */ );
/*==========================================================================*/

/* @} */

/*****************************************************************************/
/* XPVR functions section */

/** @addtogroup x37_pvr  */
/* @{ */

/*===========================================================================*/
/** @brief Enables and disables XPVR functionality.
    @param[in] enabled	Set to XFALSE to disable the PVR, or to XTRUE to enable
	@param[in] pEnabledInfo	Pointer to #XPVR_ENABLED_INFO structure
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_GetEnabled(), #E_XPVR_NOTIFY_ENABLE

 	This function can be used when an XTV client application wants
    to take control of the tuners, for example for signal strength testing.
    If enabled == XFALSE, the STB stops all the active xconnections (based on the specified enabled information) and
	does not allow any new xconnections to be created. If the #XPVR_ENABLED_INFO.enable_reason field contains an #XRECORD_REASON
	which is different than #E_XREC_ERR_REASON_OK, then the stopped recordings will be set as partially recorded with that reason
	and will not be resumed when the PVR functionality is enabled. Otherwise, the previously recorded part of those recording
 	will be removed, and they will be resumed when the PVR functionality is enabled again.
    If enabled == XTRUE, the creation of xconnections will be re-enabled.

    @note This function is asynchronous; the #E_XPVR_NOTIFY_ENABLE notification is sent when the request is completed.
    If there are no active xconnections, then the notification is sent immediately in the context of the caller.
*/
PUBFUNC XSTATUS XPVR_SetEnabled(_in_ XBOOL enabled,
                                _in_ XPVR_ENABLED_INFO *pEnabledInfo                                /* \XRPC IN */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the XPVR enabling status.
    @param[out] pEnabled	Pointer to the returned enabled status
	@param[out] pEnabledInfo	Pointer to the returned #XPVR_ENABLED_INFO structure
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_SetEnabled()
*/
PUBFUNC XSTATUS XPVR_GetEnabled(_out_ XBOOL * pEnabled                                                    /* \XRPC OUT */,
                                _out_ XPVR_ENABLED_INFO *pEnabledInfo                                     /* \XRPC OUT */ );
/*==========================================================================*/
                                                                                                  /* \XRPC_ON */

/*===========================================================================*/
/** @brief Stops the current recording of the given program ID.
    @param[in] prog_id      The program ID for recording to be stopped.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see 		#E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP, #E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL

	This is an asynchronous function, therefore the notify function is
    called when the request is completed.
	@note	If the program is also a review buffer program, the actual recording will not be stopped.
	At the end of the review buffer recording, only the part of the program that was recorded before this function was called
  	is saved.
*/
XSTATUS XPVR_StopCurrentRecording ( _in_ XPROGRAM_ID prog_id );
/*==========================================================================*/

/*=================================================================*/
/** @brief Retrieves the XPVR info for the specified program ID.
    @param[in] prog_id         The program ID of the catalog program.
    @param[out] pProg_info   The XPVR info for the specified program ID
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 	  XPVR_GetXconnInfo()
*/
XSTATUS XPVR_GetProgramInfo (
            _in_  XPROGRAM_ID prog_id,
            _out_ XPVR_PROGRAM_INFO *pProg_info                                 /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Retrieves the xconnections associated with the specified #XCONNID.
    @param[in] conn_id         The specified #XCONNID.
    @param[out] pActive_xconn  The active xconnection associated with this #XCONNID(#XCONNECTION_INVALID if none)
    @param[out] pPending_xconn The pending xconnection associated with this #XCONNID (#XCONNECTION_INVALID if none)
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_GetXconnInfo(), XPVR_GetProgramInfo()
*/
XSTATUS XPVR_GetXconnConnId(
            _in_ XCONNID      conn_id,
            _out_ XCONNECTION *pActive_xconn                    /* \XRPC OUT*/,
            _out_ XCONNECTION *pPending_xconn                   /* \XRPC OUT*/ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Queries whether a given xconnection is running (or is about to run) an elementary stream component, and returns
    middleware-specific information about this elementary stream component.
    @param[in] connection        The xconnection to query on.
    @param[in] pComponent_ref     The middleware-specific component reference of elementary stream, as defined in tv_core.h.
    @param[out] pIs_present      Whether the elementary stream component is running or about to run on the xconnection.
    @param[out] pComponent_data  Additional middleware-specific information about the elementary stream component.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_GetXconnInfo()
*/
XSTATUS XPVR_QueryStreamComponent (
            _in_  XCONNECTION  connection,
            _in_  MW_STREAM_COMPONENT_REF *pComponent_ref                                  /* \XRPC IN */,
            _out_ XBOOL        *pIs_present                                                /* \XRPC OUT*/,
            _out_ MW_STREAM_COMPONENT_DATA       *pComponent_data                          /* \XRPC OUT*/);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Queries information regarding the xconnection.
    @param[in] connection   The xconnection on which to perform the query.
    @param[out] pXcon_info   Information regarding the xconnection.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 	  XPVR_GetProgramInfo()
*/
XSTATUS XPVR_GetXconnInfo (_in_ XCONNECTION connection,
                           _out_ XPVR_XCON_INFO *pXcon_info                                /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves an array of xconnections, whose destination is a given destination.
    @param[in] pDest	        Destination of the xconnections on which the search is performed.
    @param[out] pNum_items_found Number of xconnections found. This value shall not exceed #XPVR_MAX_DESTINATION_XCONNECTIONS.
    @param[out] pConnections     Pointer to the search results array that contains the xconnections that match the criteria. {SIZEPARAM(pNum_items_found) SIZECONST (XPVR_MAX_DESTINATION_XCONNECTIONS)}
                                @note The array is allocated by the caller, and its size must be at least #XPVR_MAX_DESTINATION_XCONNECTIONS.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XPVR_FindXconnByDest(
        _in_  XLOCATOR 		 *pDest                                      /* \XRPC IN */,
        _out_ int                *pNum_items_found                           /* \XRPC OUT */,
        _out_ XCONNECTION        *pConnections                               /* \XRPC OUT SIZECONST (XPVR_MAX_DESTINATION_XCONNECTIONS) */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Starts playing the specified event from XTV Services.
    @param[in] prog_id         The identifier of the program to be played.
    @param[in] pDest    		  Reference for the destination where the event will be viewed.
    @param[in] pConfig_params   Extra parameters for the configuration.
    @param[out] pPlay_handle   Pointer to the unique handle that identifies this play request.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_StopPlay(), XPVR_RB_StartPlayReviewBuffer(), #E_XPVR_NOTIFY_START_PLAY

 	This function is asynchronous, therefore the notify function is called
    when the request is completed.
*/
XSTATUS XPVR_StartPlayEx(
            _in_  XPROGRAM_ID        prog_id,
            _in_  XLOCATOR 	     *pDest                                        /* \XRPC IN */ ,
            _in_  XPVR_PLAY_CONFIG   *pConfig_params                               /* \XRPC IN */ ,
            _out_ XCONNECTION        *pPlay_handle                                 /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Starts playing the specified VOD item.
    @param[in] pSrc         Reference for the VOD item to be viewed.
    @param[in] pDest    		  Reference for the destination where the VOD item will be viewed.
    @param[in] pConfig_params   Extra parameters for the configuration.
    @param[out] pVodPlay_handle   Pointer to the unique handle that identifies this VOD play request.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_StopPlay(), #E_XPVR_NOTIFY_START_PLAY

 	This function is asynchronous, therefore the notify function is called
                when the request is completed.
*/
XSTATUS XPVR_StartVODPlay(
            _in_  XLOCATOR				*pSrc				  /* \XRPC IN */,
            _in_  XLOCATOR 				*pDest                /* \XRPC IN */ ,
            _in_  XPVR_VOD_PLAY_CONFIG  *pConfig_params       /* \XRPC IN */ ,
            _out_ XCONNECTION			*pVodPlay_handle         /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Stops playing the specified playback connection.
    @param[in] play_handle   The handle for the play request to be stopped.
    @param[in] stop_mode     How the video is handled when playback is stopped (e.g. freezing the last frame).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_StartPlayEx(), XPVR_StartVODPlay(), XPVR_RB_StartPlayReviewBuffer(), #E_XPVR_NOTIFY_STOP_PLAY

 	This function is asynchronous, therefore the notify function is called
    when the request is completed.
*/
XSTATUS XPVR_StopPlay(
            _in_ XCONNECTION play_handle,
            _in_ XSTOP_MODE  stop_mode );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the playback speed for a given recording.
    @param[in] play_handle   The handle for play request to modify.
    @param[in] speed         The desired speed for the playback.
The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_GetSpeed(), #E_XPVR_NOTIFY_SPEED

 	This function is asynchronous, therefore the notify function is called
    when the request is completed.
*/
XSTATUS XPVR_SetSpeed(
            _in_ XCONNECTION play_handle,
            _in_ XLONG       speed );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the speed at which the specified recording is playing.
    @param[in] play_handle   The handle for the play request whose speed is requested.
    @param[out] pSpeed       The current speed for the playback.
The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_SetSpeed(), #E_XPVR_NOTIFY_SPEED
*/
XSTATUS XPVR_GetSpeed(
            _in_ XCONNECTION play_handle,
            _out_ XLONG      *pSpeed                                     /* \XRPC OUT */  );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the position from which to start playback.
    @param[in] play_handle      The handle for the play request whose position is being set.
    @param[in] origin           The point from which the position_in_ms is derived.
    @param[in] position_in_ms   The new position for the playback (in milliseconds).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_GetPosition(), #E_XPVR_NOTIFY_OFFSET

	This function is asynchronous, therefore the notify function is called when the request is completed.
*/
XSTATUS XPVR_SetPosition(
            _in_ XCONNECTION      play_handle,
            _in_ XPOSITION_OFFSET origin,
            _in_ XLONG            position_in_ms );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Get the streaming position of this connection.
    @param[in] play_handle       The xconnection whose streaming position is requested.
    @param[out] pPosition_in_ms  Pointer to the current position relative to the beginning of the file (in milliseconds).
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_SetPosition(), XPVR_GetRecordTime(), #E_XPVR_NOTIFY_OFFSET
*/
XSTATUS XPVR_GetPosition(
            _in_  XCONNECTION play_handle,
            _out_ XLONG       *pPosition_in_ms                                      /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the recording time (in UTC) for the current position on the connection.
    @param[in] play_xcon  The xconnection whose recording time is requested.
    @param[out] pRecord_time  Pointer to the returned recording time of the current playback position.
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_GetPosition()
*/
XSTATUS XPVR_GetRecordTime(_in_  XCONNECTION play_xcon,
			   _out_ XTIME    *pRecord_time                          /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the reason for the last interruption on the connection.
    @param[in] play_xconn       The xconnection to query.
    @param[out] pLast_reason    The reason for the last interruption.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  #E_XPVR_NOTIFY_REACHED_INTERRUPTION
*/
XSTATUS XPVR_GetPlayInterruptionReason (
		 _in_  XCONNECTION play_xconn,
		 _out_ XRECORD_REASON *pLast_reason                                                /* \XRPC OUT*/);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Initiates live viewing, according to the application's request.
    @param[in] pSrc   		   Reference for the event or service to be viewed.
    @param[in] pDest    		   Reference for the destination where the event will be viewed
    @param[in] pConfig_params   Extra parameters for the configuration.
    @param[out] pLive_handle	  Pointer to the unique handle that identifies this viewing if live viewing was initiated.
    @return #XSTATUS_OK                Upon successful completion; no notification will be made to the application
	@return #XSTATUS_ASYNCHRONOUS		Upon successful completion when notification can be expected when the action is completed.
    @return #XSTATUS_OK_TUNER_CHANGED 	Tuners have been switched due to a live viewing request for the same service as the current
  									live viewing and the #F_XPVR_LIVE_TUNER_NO_RETUNE was set.
    @return #XSTATUS_OK_NO_RETUNE  	A request with the action #F_XPVR_LIVE_TUNER_NO_RETUNE can be executed using the current live viewing tuner.
    @return #XSTATUS_TUNER_CONFLICT 	The request cannot be handled due to lack of available tuners, request is no longer valid.
    @return #XSTATUS_OK_TUNER_DEFERRED 	A request with strategy #F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE cannot be handled due to lack
 									of available tuners, request will be executed as soon as tuners are available for it.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_StopLiveViewing(), #E_XPVR_NOTIFY_START_LIVE

 	This function is usually asynchronous,
 	therefore if the function returns #XSTATUS_ASYNCHRONOUS, the notify function is called when the request is completed.
*/
XSTATUS XPVR_StartLive(
            _in_  XLOCATOR 		*pSrc                                                     /* \XRPC IN */,
            _in_  XLOCATOR 		*pDest                                                    /* \XRPC IN */,
            _in_  XPVR_LIVE_CONFIG      *pConfig_params                                           /* \XRPC IN */,
            _out_ XCONNECTION           *pLive_handle                                             /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This function informs XTV Services that the application
                is no longer interested in viewing the live event.
    @param[in] live_handle   The unique handle that identifies this viewing session

    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_StartLive(), XPVR_StopLiveOnDestination(), #E_XPVR_NOTIFY_STOP_LIVE

	 This function is asynchronous, therefore the notify function is called when the request is completed.
*/
XSTATUS XPVR_StopLiveViewing( _in_ XCONNECTION live_handle );
/*==========================================================================*/

/*===========================================================================*/
/** @brief This function informs XTV Services that the application
                is no longer interested in any live viewing related to the given destination.
    @param[in] pDest  The destination for which all live requests are to be stopped.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_StartLive(), XPVR_StopLiveViewing(), #E_XPVR_NOTIFY_STOP_LIVE

	This function is asynchronous, therefore the notify function is called when the request is completed.
*/
XSTATUS XPVR_StopLiveOnDestination( _in_ XLOCATOR *pDest                                   /* \XRPC IN */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief This function returns the live xconnection running on the specified destination.
    @param[in] pDest		   Reference to the destination for which live viewing is queried.
    @param[out] pLive_xconn     The unique identifier of the live viewing running on the given destination,
 							#XCONNECTION_INVALID if there is no live viewing.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_GetLiveTuner()
*/
XSTATUS XPVR_GetLiveXconnection(
		_in_ XLOCATOR *pDest                                          /* \XRPC IN */,
		_out_ XCONNECTION *pLive_xconn                                /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief This function returns the number of the tuner used for live viewing for the given destination.
    @param[in] pDest		   Reference for the destination for which live viewing is queried
    @param[out] pTuner_num     The number of the tuner used for live viewing.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_GetLiveXconnection()
*/
XSTATUS XPVR_GetLiveTuner(
		_in_ XLOCATOR *pDest                                      /* \XRPC IN */,
		_out_ XULONG *pTuner_num                                  /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the tuning (signal) state of the system, and how much time elapsed from the previous change of the tuning state.
    @param[out] pTuningConnState     The tuning state of the system.
    @param[out] pStateDuration       The time elapsed since the last change to the tuning state of the system.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see #E_XPVR_NOTIFY_TUNING_STATE_CHANGED
*/
XSTATUS XPVR_GetTuningState(
		_out_ XPVR_TUNING_STATE *pTuningConnState                                /* \XRPC OUT */ ,
		_out_ XDURATION *pStateDuration                                          /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Initiates a review buffer recording.
	@param[in] pSrc   	  Reference for the event on which to start recording the review buffer, i.e. the current event
  							on the service.
	@param[in] pDest	 Review buffer destination (for example, the destination of the live viewing the review buffer is connected with).
	@param[in] pRb_config	 	Review buffer configuration parameters
	@param[out] pRb_handle	 Pointer to the returned unique  handle that identifies the review buffer.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_RB_StopReviewBuffer(), #E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD

 	This function is asynchronous, therefore the notify function is called when the request is completed.
*/
PUBFUNC XSTATUS XPVR_RB_StartReviewBuffer (     _in_ XLOCATOR			*pSrc                                  /* \XRPC IN */,
				        	_in_ XLOCATOR			*pDest                                 /* \XRPC IN */,
						_in_ XPVR_RB_CONFIG		*pRb_config                            /* \XRPC IN */,
						_out_ XPVR_RB_HANDLE	        *pRb_handle                            /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/

/** @brief Stops a review buffer recording.
    @param[in] rb_handle	  The handle of the review buffer to be stopped.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_RB_StartReviewBuffer(), #E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD

 	This function is asynchronous, therefore the notify function is called when the request is completed.
    @note This call will only stop the recording of the review buffer, but it will not stop the playback of the review buffer file.
*/
XSTATUS XPVR_RB_StopReviewBuffer (_in_ XPVR_RB_HANDLE rb_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns information regarding the current review buffer recording.
    @param[in] rb_handle    			   The handle of the review buffer to which the query relates.
    @param[out] pRb_info	  Pointer to the returned review buffer info.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_IsInReviewBufferDepth()
*/
XSTATUS XPVR_RB_GetReviewBufferInfo (
		_in_ XPVR_RB_HANDLE rb_handle,
		_out_ XPVR_RB_INFO *pRb_info                                  /* \XRPC OUT */);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Starts playback of the specified review buffer recording from XTV Services.
    @param[in] rb_handle    			  The handle to the review buffer being played back.
    @param[in] pPlay_dest     		  The destination of the playback.
    @param[in] speed         		  The speed at which to start playing the review buffer recording.
The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed.
    @param[in] origin        		  The point from which the position_in_ms is derived.
    @param[in] position_in_ms		  The offset from which to play (in milliseconds).
    @param[out] pRb_play_xcon  	 	  The unique handle that identifies this playback request.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_StopPlay(), XPVR_StartPlayEx(), #E_XPVR_NOTIFY_START_PLAY

 	This function is asynchronous, therefore the notify function is called
    when the request is completed.
 	@note In order to maintain the conflict functionality, XTV Services internally requests live viewing with #F_XPVR_LIVE_TUNER_ALLOCATE
  	turned on. It is the application's responsibility to close this live viewing request when leaving the channel. The request will cause
 	live viewing connection currently running on the destination to stop.
*/
XSTATUS XPVR_RB_StartPlayReviewBuffer(
			_in_  XPVR_RB_HANDLE	rb_handle,
		_in_  XLOCATOR 		*pPlay_dest                                   /* \XRPC IN */,
            _in_  XLONG            speed,
            _in_  XPOSITION_OFFSET origin,
            _in_  XLONG            position_in_ms,
		_out_ XCONNECTION	*pRb_play_xcon                                  /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns whether the current playback position is within the depth of the review buffer.
    @param[in] rb_play_xconn		   The reference for the playback of the review buffer.
    @param[out] pb_IsInRBDepth	      Whether the current playback position is within the review buffer depth.
 									XTRUE if the current playback position is within the review buffer depth, XFALSE otherwise.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_RB_GetReviewBufferInfo()

 	This position is used by XTV Services as a criteria for determining the extent of the recording included in the review buffer.
 	The application uses this function to determine when to warn the viewer prior to deleting part of the review buffer recording.
*/
XSTATUS XPVR_IsInReviewBufferDepth (
		_in_ XCONNECTION rb_play_xconn,
		_out_ XBOOL * pb_IsInRBDepth                                           /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief  Connects a client with a destination; marks the client as running on the specified destination (e.g. display or network).
    @param[in] pDest  The pointer to the destination locator.
    @param[in] xclient_id  The ID of the client to be connected to the destination
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_RemoveDestinationClient()
*/
PUBFUNC XSTATUS XPVR_AddDestinationClient(_in_ XLOCATOR * pDest                                  /* \XRPC IN */ ,
										  _in_ XCLIENT_ID xclient_id);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Disconnects a client from a destination; marks the client as not running on the specified destination (e.g. display or network).
    @param[in] pDest  The pointer to the destination locator.
    @param[in] xclient_id The ID of the client to be disconnected from the destination.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_AddDestinationClient()
*/
PUBFUNC XSTATUS XPVR_RemoveDestinationClient(_in_ XLOCATOR * pDest                                  /* \XRPC IN */,
											 _in_ XCLIENT_ID xclient_id);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the active clients on a destination.
    @param[in] pDest  The pointer to the destination locator.
    @param[out] pNum_xclients  The pointer to the returned number of clients that are active on the destination.
    @param[out] pXclient_id   The pointer to an array of returned client IDs {SIZEPARAM(pNum_xclients) SIZECONST(XPVR_MAX_DESTINATION_XCLIENTS)}
        @note The array is allocated by the caller, and its size must be at least #XPVR_MAX_DESTINATION_XCLIENTS.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_GetClientDestinations()
*/
PUBFUNC XSTATUS XPVR_GetDestinationClients(_in_ XLOCATOR * pDest                                    /* \XRPC IN */,
					   _out_ int * pNum_xclients                                /* \XRPC OUT */,
					   _out_ XCLIENT_ID * pXclient_id                           /* \XRPC OUT SIZECONST(XPVR_MAX_DESTINATION_XCLIENTS) */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the destinations connected to a client.
    @param[in] xclient_id  The client ID.
    @param[out] pNum_dest  The pointer to the returned number of destinations that the client is active on.
    @param[out] pDest   The pointer to an array of returned destinations. {SIZEPARAM(pNum_dest) SIZECONST(XPVR_MAX_XCLIENT_DESTINATIONS)}
        @note The array is allocated by the caller, and its size must be at least #XPVR_MAX_XCLIENT_DESTINATIONS.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_GetDestinationClients()
*/
PUBFUNC XSTATUS XPVR_GetClientDestinations(_in_ XCLIENT_ID xclient_id,
					   _out_ int       * pNum_dest                  /* \XRPC OUT */ ,
					   _out_ XLOCATOR  * pDest                      /* \XRPC OUT */ );
/*==========================================================================*/

/* @} */

/*****************************************************************************/
/* XCLIENT functions section */

/** @addtogroup x37_client  */
/* @{ */

/*===========================================================================*/
/** @brief Adds a new client to the client database.
    @param[in] client_name	   The client's unique name. {SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN)}
    @param[out] pClient_id	  The new client's ID.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  XCLIENT_Delete(), XCLIENT_Open()

    @note When this function is called again with the same client name, XCLIENT checks whether the client is already in the client's database, and returns the existing client ID.
*/
PUBFUNC XSTATUS XCLIENT_Add(_in_ XUCHAR * client_name                                                 /* \XRPC IN SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN) */ ,
		            _out_ XCLIENT_ID *pClient_id                                              /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Deletes a client from the client database.
    @param[in] client_id	  The ID of client to delete.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  XCLIENT_Add(), XCLIENT_Close()

    @note This function also cleans up all resources associated with the client.
*/
PUBFUNC XSTATUS XCLIENT_Delete(_in_ XCLIENT_ID client_id);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Finds a client in the client database.
    @param[in] client_name	   The client's unique name. {SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN)}
    @param[out] pClient_id	  The client ID of the client that was found.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCLIENT_FindByName(_in_ XUCHAR * client_name                    /* \XRPC IN SIZENULL SIZECONST(XCLIENT_MAX_NAME_LEN) */ ,
				   _out_ XCLIENT_ID *pClient_id                                 /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Opens a client session.
    @param[in] client_id	  The client ID of opened client
    @param[in] notify_type	   The type of event notifications to the client.
    @param[in] func		   The client notify function if notify_type is #E_XCLIENT_NOTIFY_TYPE_FUNCTION.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see XCLIENT_Close(), XCLIENT_IsOpen()

    @note If this function is called with the same client ID twice, it returns an error.
*/
PUBFUNC XSTATUS XCLIENT_Open(_in_ XCLIENT_ID client_id,
		_in_ XCLIENT_NOTIFY_TYPE notify_type,
		_in_ XCLIENT_notifyFUNC func                                             /* \XRPC CALLBACK(300) */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Closes the client session.
    @param[in] client_id	   The ID of client being closed
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see XCLIENT_Open(), XCLIENT_IsOpen()

    @note This call also cleans up XTV resources associated with the client (e.g. catalog handles).
*/
PUBFUNC XSTATUS XCLIENT_Close(_in_ XCLIENT_ID client_id);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Checks if the client is currently open.
    @param[in] client_id	   The ID of client being queried.
    @param[out] pIsOpen	 XTRUE if the client is opened, XFALSE otherwise.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see XCLIENT_Open(), XCLIENT_Close()
*/
PUBFUNC XSTATUS XCLIENT_IsOpen(_in_ XCLIENT_ID client_id,
			       _out_ XBOOL* pIsOpen                                   /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a numeric property of the client.
    @param[in] client_id	   The ID of client for which the property is to be set.
    @param[in] prop_num	   The number of property to set.
    @param[in] val		   The new value for the property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see XCLIENT_GetPropNumber(), XCLIENT_SetPropString(), XCLIENT_SetPropData()

  	@note The data referred by val should be in the actual size of the numeric property to be set. E.g. if setting a property of
  	size #XUSHORT, then the type of val should also be #XUSHORT.
*/
PUBFUNC XSTATUS XCLIENT_SetPropNumber(_in_ XCLIENT_ID     client_id,
		_in_ XCLIENT_PROP prop_num,
		_in_ XULONG         val);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a numeric property of the client.
    @param[in] client_id    The ID of client for which the property is to be retrieved.
    @param[in] prop_num    The number of property to retrieve.
    @param[out] pVal   The value of the property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see XCLIENT_SetPropNumber(), XCLIENT_GetPropString(), XCLIENT_GetPropData()

  	@note The size of the memory referred to by *pVal should be the same as the actual size of the property. E.g. if the property
  	is of size #XUSHORT, than the pVal should actually point to an #XUSHORT variable and not to an #XULONG variable.
*/
PUBFUNC XSTATUS XCLIENT_GetPropNumber(_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _out_ XULONG         *pVal                                             /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a string property of the client.
    @param[in] client_id    The ID of client for which the property is to be set.
    @param[in] prop_num    The number of property to set.
    @param[in] str          The new value for the property {SIZENULL SIZECONST(256)}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see XCLIENT_GetPropString(), XCLIENT_SetPropNumber(), XCLIENT_SetPropData()
*/
PUBFUNC XSTATUS XCLIENT_SetPropString( _in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP  prop_num,
            _in_ XUCHAR         *str                                               /* \XRPC IN SIZENULL SIZECONST(256) */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a string property for the client.
    @param[in] client_id    The ID of client for which the property is to be retrieved.
    @param[in] prop_num    The number of property to retrieve.
    @param[out] pStr          The value of the property.  {SIZENULL SIZECONST(256)}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see XCLIENT_SetPropString(), XCLIENT_GetPropNumber(), XCLIENT_GetPropData()
*/
PUBFUNC XSTATUS XCLIENT_GetPropString(_in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP prop_num,
            _out_ XUCHAR         *pStr                                            /* \XRPC IN OUT SIZENULL SIZECONST(256) */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets a data property for the client.
    @param[in] client_id   The ID of client for which the property is to be set.
    @param[in] prop_num    The number of property to set.
    @param[in,out] pData   The new value of the property.
         				The length field of the XDATA* parameter that is passed in is the length of pData -> data,
 						it should not exceed maximum length of the property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see XCLIENT_GetPropData(), XCLIENT_SetPropString(), XCLIENT_SetPropNumber()
*/
PUBFUNC XSTATUS XCLIENT_SetPropData( _in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP prop_num,
            _in_out_ XCDATA         *pData                                            /* \XRPC IN */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves a data property for the client.
    @param[in] client_id    ID of client to retrieve property for
    @param[in] prop_num    number of property to retrieve
    @param[in,out] pData   property value
    @param[in,out] pData     The current data for that property.
          				The length field of the XDATA* parameter that is passed in by the caller is the available space for data as
 						allocated by the caller and should not exceed the maximum length of the property.
 						XCATALOG is responsible for not using more than the available
						space as specified by that field.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see XCLIENT_SetPropData(), XCLIENT_GetPropString(), XCLIENT_GetPropNumber()
*/
PUBFUNC XSTATUS XCLIENT_GetPropData(_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _in_out_ XDATA          *pData                                            	/* \XRPC IN OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Locks the client database (prevents other threads from accessing the database).
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  XCLIENT_Unlock()
*/
PUBFUNC XSTATUS XCLIENT_Lock(void);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Unlocks the client database (allows other threads to access the database).
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  XCLIENT_Lock()
*/
PUBFUNC XSTATUS XCLIENT_Unlock(void);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the size and type of a specific client database property.
    @param[in] prop_num       The property for which information is requested.
    @param[out] pNum_items    Number of items the property contains.
	@note For regular numeric properties: The number is 1.
	For array properties: The number is the maximum allocated number of array elements, and the type is numeric.
	For string properties: The number is the maximum allocated number of characters in the string.
    @param[out] pProp_type    The type of property.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCLIENT_GetPropertyInfo (_in_ XCLIENT_PROP prop_num,
	  	                         _out_ XUSHORT *pNum_items                                                 /* \XRPC OUT */ ,
		                         _out_ XPROP_TYPE *pProp_type                                              /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Passes a notification to other XTV clients, either to a single XTV client, or broadcast to all clients.
    @param[in] from_client_id  The #XCLIENT_ID from which the notification will be sent.
    @param[in] to_client_id  The #XCLIENT_ID for the specific client that will receive the notification, or #XCLIENT_ILLEGAL_ID for passing the notification to all clients.
    @param[in] event  The notification event. (#XNOTIFY_PAYLOAD.reason)
    @param[in] identifier  Part 1 (#XNOTIFY_PAYLOAD.identifier) of the payload data.
    @param[in] result  Part 2 (#XNOTIFY_PAYLOAD.result) of the payload data.
 	@param[in] pNotify_filter_data The pointer to the data for filtering  this notification according to the client filters.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	Additional filtering options are available to allow passing the notifications only to the relevant clients, according to the
	client's request.
*/
PUBFUNC XSTATUS XCLIENT_SendNotification(
	     	 _in_ XCLIENT_ID from_client_id,
	     	 _in_ XCLIENT_ID to_client_id,
            _in_ XUSHORT event,
            _in_ XULONG identifier,
            _in_ XULONG result,
	         _in_ XCLIENT_NOTIFY_FILTER_DATA* pNotify_filter_data                   /* \XRPC IN */ );
/*==========================================================================*/

/* @} */

/*****************************************************************************/
/* XQUOTA functions section */

/** @addtogroup x37_quota  */
/* @{ */

/*===========================================================================*/
/** @brief     Retrieves the maximum size of the quota (in KB).
    @param[in] id 		The identifier for the quota.
    @param[out] pSize 		The maximum size of the quota (in KB).
    @return #XSTATUS_OK             Upon successful completion.
	@return #XQUOTA_ERR_INVALID_PARAMS if quota is not present.
    @return Other #XSTATUS value if an error occurred.
    @see  XQUOTA_GetMaxSizeInSeconds()
*/
PUBFUNC XSTATUS XQUOTA_GetMaxSizeInKB(_in_ XQUOTA_ID id,
				      _out_ XULONG* pSize                                      /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief     Retrieves the size of the free space in the quota (in KB).
    @param[in] id 		The identifier for the quota.
    @param[out] pSize 		The Free size of the quota (in KB).
    @return #XSTATUS_OK             Upon successful completion.
	@return #XQUOTA_ERR_INVALID_PARAMS if quota is not present.
    @return #XQUOTA_ERR_OVER_SIZE    if quota contains more content than its size.
    @return Other #XSTATUS value if an error occurred.
    @see  XQUOTA_GetFreeSizeInSeconds()
*/
PUBFUNC XSTATUS XQUOTA_GetFreeSizeInKB(_in_ XQUOTA_ID id,
				       _out_ XULONG* pSize                                    /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief     Retrieves the size of the used space in the quota (in KB).
    @param[in] id 		The identifier for the quota.
    @param[out] pSize 		The used size of the quota (in KB).
    @return #XSTATUS_OK             Upon successful completion.
	@return #XQUOTA_ERR_INVALID_PARAMS if quota is not present.
    @return Other #XSTATUS value if an error occurred.
 	@see  XQUOTA_GetUsedSizeInSeconds()
*/
PUBFUNC XSTATUS XQUOTA_GetUsedSizeInKB(_in_ XQUOTA_ID id,
				       _out_ XULONG* pSize                                    /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief     Retrieves the maximum size of a space in the quota in seconds.
    @param[in] id 		The identifier for the quota.
    @param[out] pDuration  The maximum duration of the quota (estimation in seconds).
    @return #XSTATUS_OK             Upon successful completion.
	@return #XQUOTA_ERR_INVALID_PARAMS if quota is not present.
    @return Other #XSTATUS value if an error occurred.
 	@see  XQUOTA_GetMaxSizeInKB()
*/
PUBFUNC XSTATUS XQUOTA_GetMaxSizeInSeconds(_in_ XQUOTA_ID id,
					   _out_ XDURATION* pDuration                        /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief     Retrieves size of the free space in the quota in seconds.
    @param[in] id 		The identifier for the quota.
    @param[out] pDuration  The duration of the quota that is free (estimation in seconds).
    @return #XSTATUS_OK             Upon successful completion.
	@return #XQUOTA_ERR_INVALID_PARAMS if quota is not present.
    @return #XQUOTA_ERR_OVER_SIZE    if quota contains more content than its size.
    @return Other #XSTATUS value if an error occurred.
 	@see  XQUOTA_GetFreeSizeInKB()
*/
PUBFUNC XSTATUS XQUOTA_GetFreeSizeInSeconds(_in_ XQUOTA_ID id,
		       		  	    _out_ XDURATION* pDuration                       /* \XRPC OUT */  );
/*==========================================================================*/

/*===========================================================================*/
/** @brief     Retrieves size of the free space in the quota in seconds.
    @param[in] id 		The identifier for the quota.
    @param[out] pDuration  The duration of the quota used (estimation in seconds)
    @return #XSTATUS_OK             Upon successful completion.
	@return #XQUOTA_ERR_INVALID_PARAMS if quota is not present.
    @return Other #XSTATUS value if an error occurred.
 	@see  XQUOTA_GetUsedSizeInKB()
*/
PUBFUNC XSTATUS XQUOTA_GetUsedSizeInSeconds(_in_ XQUOTA_ID id,
				  	    _out_ XDURATION* pDuration                       /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief	This function sets pIs_present to XTRUE if quota quota_id is defined.
    @param[in] quota_id     Quota`s identifier
    @param[out] pIs_present  	XTRUE if the quota is present, otherwise XFALSE
    @return #XSTATUS_OK             Upon successful completion.
	@return #XQUOTA_ERR_OUT_OF_RANGE if quota id is outside quota ids range.
    @return Other #XSTATUS value if an error occurred.

	This function will be accessible even if the disk is currently in sleep mode.
*/
PUBFUNC XSTATUS XQUOTA_IsPresent (_in_ XQUOTA_ID quota_id,
                                  _out_ XBOOL* pIs_present                             /* \XRPC OUT */ );
/*==========================================================================*/
/* @} */

/*****************************************************************************/
/* XKEYWORDS functions section */

/** @addtogroup x37_keywords  */
/* @{ */

/*===========================================================================*/
/** @brief Opens a new keyword table context.
  	@param[in] keywords_table      The keyword table on which to open the view.
    @param[in,out] p_keywords_handle		Pointer to the new view handle.
    @param[in] keywords_name	 The name for the new keyword view (for debug purposes only). {SIZENULL SIZECONST(256)}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see XKEYWORDS_Close()
*/
PUBFUNC XSTATUS XKEYWORDS_Open ( _in_		XKEYWORDS_TABLE		keywords_table,
 	                             _in_out_	XKEYWORDS_HANDLE	*p_keywords_handle                 /* \XRPC IN OUT */ ,
                                _in_		XCHAR			*keywords_name             /* \XRPC IN SIZENULL SIZECONST(256) */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Closes a keyword view.
    @param[in] keywords_handle  The handle for the keyword view.   {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XKEYWORDS_Open()
*/
PUBFUNC XSTATUS XKEYWORDS_Close ( _in_ XKEYWORDS_HANDLE keywords_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Inserts keyword_data into the database.
    @param[in] keywords_handle    A handle to a previously opened keyword view. {HANDLE}
    @param[in] p_keyword_data	   The keyword data that should be added.
    @param[out] p_keyword_key	  A key uniquely identifying the data. In case
						  			of failure, the key is invalid.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XKEYWORDS_ERR_KEYWORD_EXISTS	If data already exists in the database.
    @return Other #XSTATUS value if another error occurred.
    @see  XKEYWORDS_DeleteKeyword()

	@note There is no need to check for duplicate values before
	inserting keyword_data with XKEYWORDS_AddKeyword() since
	this function does the check and returns an appropriate
	#XSTATUS if a duplicate exists.
*/
PUBFUNC XSTATUS XKEYWORDS_AddKeyword (
			_in_	XKEYWORDS_HANDLE	keywords_handle,
			_in_	XKEYWORDS_DATA		*p_keyword_data                               /* \XRPC IN */ ,
			_out_	XKEYWORDS_KEY		*p_keyword_key                                /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Deletes the record identified by a keyword key.
    @param[in] keywords_handle    A handle to a previously opened keyword view. {HANDLE}
    @param[in] p_keyword_key	   Pointer to key uniquely identifying the keyword.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XKEYWORDS_ERR_NO_SUCH_KEYWORD	If the key does not exist in database.
    @return other #XSTATUS value if another error occurred.
    @see  XKEYWORDS_AddKeyword()
*/
PUBFUNC XSTATUS XKEYWORDS_DeleteKeyword (
			_in_	XKEYWORDS_HANDLE	keywords_handle,
			_in_	XKEYWORDS_KEY		*p_keyword_key                                /* \XRPC IN */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the data associated with a given keyword key.
    @param[in] keywords_handle    A handle to the keyword view  {HANDLE}
    @param[in] p_keyword_key	   A key uniquely identifying the requested data
    @param[out] p_keyword_data	  The data associated with the provided key. In case
						  of failure, the data is invalid.
    @return #XSTATUS_OK             Upon successful completion.
    @return #XKEYWORDS_ERR_NO_SUCH_KEYWORD	If the key does not exist in the database.
	@return Other #XSTATUS value if another error occurred.
*/
PUBFUNC XSTATUS XKEYWORDS_GetKeyword (
			_in_	XKEYWORDS_HANDLE	keywords_handle,
			_in_	XKEYWORDS_KEY		*p_keyword_key                                   /* \XRPC IN */ ,
			_out_	XKEYWORDS_DATA		*p_keyword_data                                  /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Filters and sorts the keyword view according to the criteria
	given in the filter and sort data.
    @param[in] keywords_handle		The handle for the view to be sorted. {HANDLE}
    @param[in] p_filter_data			Pointer to the filtering data.
	@param[in] p_sort_data			Pointer to the sorting data.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @note This function modifies the context of the view handle.
*/
PUBFUNC XSTATUS XKEYWORDS_SetFilterSortData(
			_in_ XKEYWORDS_HANDLE		keywords_handle,
			_in_ XKEYWORDS_FILTER_DATA	*p_filter_data                             /* \XRPC IN */ ,
			_in_ XKEYWORDS_SORT_DATA	*p_sort_data                               /* \XRPC IN */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Iterates over a given keyword view.
    @param[in] keywords_handle	   The handle for the view to be iterated.  {HANDLE}
    @param[in] p_prev_keyword_key	   A key identifying where the iterator should start. For the first entry, use the invalid key.
    @param[out] p_next_keyword_key	  The key identifying the entry after the entry identified by pPrev_keyword_key in the view identified by
	                                     keywords_handle. In case of failure, the key is invalid.
	@param[out] p_next_keyword_data  The data of the entry identified by p_next_keyword_key in the view identified by
                                   keywords_handle. In case of failure, the data is invalid.

    @return #XSTATUS_OK             Upon successful completion.
    @return other #XSTATUS value if other error occurred
*/
PUBFUNC XSTATUS  XKEYWORDS_FindNextInView (
			_in_  XKEYWORDS_HANDLE	keywords_handle,
			_in_  XKEYWORDS_KEY	*p_prev_keyword_key                             /* \XRPC IN */ ,
			_out_ XKEYWORDS_KEY	*p_next_keyword_key                             /* \XRPC OUT */ ,
			_out_ XKEYWORDS_DATA	*p_next_keyword_data                            /* \XRPC OUT */ ) ;
/*==========================================================================*/
/* @} */

/*****************************************************************************/
/* XDEVICEMAN functions section */

/** @addtogroup x37_deviceman  */
/* @{ */


/*===========================================================================*/
/** @brief Register a device manager client for notifications of devices events
    @param[in] clientName  client name - for debug purposes  {SIZENULL SIZECONST(256)}
	@param[in] notifyDevices  a list of devices on which the client wants to receive notifications - a bitwise OR of
		#DEVICEMAN_DEVICE values, or #E_DEVICEMAN_DEVICE_ALL if client wants notifications on all devices
    @param[out] phClient  pointer to return a client handle
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  XDEVICEMAN_UnregisterClient()

	@note: A new client registeration does not cause devices to change their state - e.g. their
	power save mode or power state.
*/
PUBFUNC XSTATUS XDEVICEMAN_RegisterClient(_in_ XCHAR * clientName                          /* \XRPC IN SIZENULL SIZECONST(256)*/ ,
           _in_ XULONG notifyDevices,
           _out_ DEVICEMAN_CLIENT_HANDLE * phClient         /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Unregisters a device manager client.
    @param[in] hClient  client handle
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  XDEVICEMAN_RegisterClient()
*/
PUBFUNC XSTATUS XDEVICEMAN_UnregisterClient(_in_ DEVICEMAN_CLIENT_HANDLE hClient);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Set the device power requirement of a registered client.
    @param[in] hClient client handle
	@param[in] device device id (or #E_DEVICEMAN_DEVICE_ALL for all devices)
    @param[in] isPowerNeeded  TRUE if the client needs device access, FALSE if not
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  XDEVICEMAN_GetClientPowerNeed()

	This call may cause the device to change its power state. The device manager decides
	the power up/down policy of a device according to the registered clients power need and
	power save settings.
*/
PUBFUNC XSTATUS XDEVICEMAN_SetClientPowerNeed(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
               _in_ DEVICEMAN_DEVICE device,
               _in_ XBOOL isPowerNeeded);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Get the device power requirement of a registered client.
    @param[in] hClient client handle
	@param[in] device device id
    @param[out] pIsPowerNeeded pointer to return the client power requirement for the device
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  XDEVICEMAN_SetClientPowerNeed()
*/
PUBFUNC XSTATUS XDEVICEMAN_GetClientPowerNeed(_in_ DEVICEMAN_CLIENT_HANDLE hClient,
               _in_ DEVICEMAN_DEVICE device,
               _out_ XBOOL * pIsPowerNeeded                /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief get the device current power state
    @param[in] device  device id
    @param[out] pPowerState  pointer to return the device current power state
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see  XDEVICEMAN_SetClientPowerNeed(), XDEVICEMAN_GetClientPowerNeed()
*/
PUBFUNC XSTATUS XDEVICEMAN_GetPowerState(_in_ DEVICEMAN_DEVICE device,
          _out_ DEVICEMAN_POWER_STATE * pPowerState             /* \XRPC OUT */ );
/*==========================================================================*/
/* @} */

/*****************************************************************************/
/* General utility functions section */

/** @addtogroup x37_util  */
/* @{ */

/*===========================================================================*/
/** @brief Retrieves the disk size in seconds.
    @param[out] pDuration     The disk size in seconds.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	This value is based on the assumed bitrate.
*/
PKGFUNC XSTATUS XUTIL_DiskSizeInSeconds (_out_ XDURATION *pDuration                  /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the disk used size in seconds.
    @param[out] pDuration     The disk size used in seconds.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	This value is based on the assumed bitrate.
*/
PKGFUNC XSTATUS XUTIL_DiskUsedSizeInSeconds (_out_ XDURATION *pDuration             /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the disk free size in seconds.
    @param[out] pDuration     The disk free size in seconds.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	This value is based on the assumed bitrate.
*/
PKGFUNC XSTATUS XUTIL_DiskFreeSizeInSeconds (_out_ XDURATION *pDuration            /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the disk size.
    @param[out] pSize     The size of the disk (in KB).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XUTIL_DiskSizeInKB (_out_ XULONG *pSize                            /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the free disk size.
    @param[out] pSize     The amount of free disk (in KB).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XUTIL_DiskFreeSizeInKB (_out_ XULONG *pSize                        /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the used disk size.
    @param[out] pSize   The amount of disk used (in KB).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XUTIL_DiskUsedSizeInKB (_out_ XULONG *pSize                        /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Executes a hard disk format.
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	The STB automatically restarts after the disk format ends.
*/
PUBFUNC XSTATUS XUTIL_DiskFormat(void);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns a handle for the CA record handle that corresponds to the given CA Service ID.
    @param[in] caServiceId		   The CA Service ID received from the Verifier.
    @param[out] pCaHandle	      The handle to the CA record handle that matches the CA Service ID.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS XUTIL_GetCaHandleByCaServiceId (_in_ XDATA caServiceId,
                                        _out_ XDATA *pCaHandle                     /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the XTV Services version string.
    @param[out] version_string		   The XTV Services version string.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS XUTIL_GetVersionString (_out_ XSTRING version_string );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Executes the Clean Up Process.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	This function shuts down the XTV PVR
	Services and then restarts the STB. Once the box restarted, the XTV PVR
	Services cleans up any recorded file on the disk that have no corresponding entry in
	the @ref x37_catalog. The STB returns to normal functioning when the cleanup is finished.
*/
PUBFUNC XSTATUS XUTIL_DiskCleanUp(void);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Delays execution of the task from which this call has been made.
    @param[in] value  The duration of the delay (in milliseconds).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	This function can be used by the application for performing a sleep() operation.
*/
PUBFUNC XSTATUS XUTIL_Delay(_in_ XULONG value);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Terminates the XTV modules.
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

  @note	MUST NOT BE CALLED UNDER PSC CONTEXT !!!!!!
*/
PUBFUNC XSTATUS XUTIL_XTV_Term(void);
/*==========================================================================*/
                                                                                                                                                                /* \XRPC_OFF */
/*===========================================================================*/
/** @brief Performs a disk test.
	 @param[in] drive_id  A drive identifier, maximum size of #XUTIL_DRIVE_NAME_MAX_LEN. {SIZECONST(XUTIL_DRIVE_NAME_MAX_LEN)}
	 @param[in] test_id  ID of the test to be run.
	 @param[in] pInParams  Data for the test to be run (depends on the test), maximum data size is #XUTIL_DISK_TEST_MAX_DATA_LEN, {SIZECONST(XUTIL_DISK_TEST_MAX_DATA_LEN)}
 						may be set to #XNULL if no data	is passed.
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
 	 @see 	XUTIL_DISK_AbortTest(), #E_XUTIL_NOTIFY_DISK_CHECK_RESULT

 	 Exact values for parameters are beyond the scope of this document.
*/
PUBFUNC XSTATUS XUTIL_DISK_ExecuteTest(_in_ XUCHAR* drive_id, _in_ XULONG test_id, _in_ XCDATA *pInParams);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Aborts a previously started disk test initiated by a call to XUTIL_DISK_ExecuteTest().
  	@param[in] drive_id The same drive identifier as used in the call to XUTIL_DISK_ExecuteTest().
    @param[out] pResult Result of the abort request.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see 	XUTIL_DISK_ExecuteTest()

	Exact values for parameters are beyond the scope of this document.
*/

PUBFUNC XSTATUS XUTIL_DISK_AbortTest(_in_ XUCHAR* drive_id, _out_ XULONG *pResult);

/*==========================================================================*/

/*===========================================================================*/
/** @brief  Initiates a warm boot sequence of the STB.
    @return Box is restarted, function not returning       Upon successful completion.
    @return #XSTATUS other than #XSTATUS_OK value if an error occurred.
*/
PUBFUNC XSTATUS XUTIL_WarmBoot(void);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns fatal error status data.
    @param[out] pFatal_error_status Fatal error status data, buffer should not exceed   {SIZECONST(XUTIL_MAX_FATAL_ERROR_STATUS)}
	#XUTIL_MAX_FATAL_ERROR_STATUS
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XUTIL_GetFatalErrorStatus (_in_out_ XDATA* pFatal_error_status);
/*==========================================================================*/
																																                                /* \XRPC_ON */
/* @} */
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
/* @} */

/** @addtogroup x37_conflict_deprecated */
/* @{ */

/* old XCONFLICT definitions section */

typedef XCATHANDLE      XCONHANDLE; /*!< @brief Conflict object handle */

#define XCONHANDLE_ILLEGAL       ((XCONHANDLE) 0) /*!< @brief Illegal conflict handle value */

#define _XCONFLICT_MODULE  (18) /*!< @brief Conflict deprecated module. */

/* XCONFLICT error codes */
#define XCONFLICT_WARN_INVALID_HANDLE  X_WARN_CREATE(_XCONFLICT_MODULE,XSTATUS_INVALID_HANDLE,"")  /*!< @brief Conflict module
                                                                                                            accessed with invalid handle. */


/** @brief conflict types */
/* If this enum has changed please correct type2str.c file */
typedef enum XCONFLICT_TYPE_ {
	E_XCONFLICT_TYPE_UNDEF = 0,

    E_XCONFLICT_TYPE_TUNER_IMMEDIATE, /*!< @brief Current tuner conflict */
    E_XCONFLICT_TYPE_TUNER_BOOKING, /*!< @brief Predicted tuner conflict between booked programs*/
    E_XCONFLICT_TYPE_DISK_IMMEDIATE, /*!< @brief Current disk conflict */
    E_XCONFLICT_TYPE_DISK_BOOKING, /*!< @brief Predicted disk conflict for booked programs*/

    E_XCONFLICT_TYPE_TUNER_BOOKING_HIGHER_PRIORITY, /*!< @brief Prediction whether a program will
													be recorded (i.e. whether the program will survive when a conflict
													exists); the program may not be fully recorded due to other programs of higher priority that would occupy the tuner. */

    E_XCONFLICT_TYPE_LAST    /* dummy - last enum value */
} XCONFLICT_TYPE;

	/* conflict notifications */
#define    E_XCONFLICT_NOTIFY_OCCURRED  (350)        /*!< @brief A conflict has occurred for a program.
											    @id Program ID of the conflicting program
											    @payload unsigned_short_val[0] : conflict type, one of the #XCONFLICT_TYPE values.
											   	@group #F_XCLIENT_MSG_GROUP_CONFLICT_OCCURRED   */
#define    E_XCONFLICT_NOTIFY_RESOLVED (351)      /*!< @brief A conflict has been resolved for a program (not implemented for this phase)
											    @id Program ID of the conflicting program
											    @payload unsigned_short_val[0] : conflict type, one of the #XCONFLICT_TYPE values.
											   	@group #F_XCLIENT_MSG_GROUP_CONFLICT_RESOLVED   */
/* @} */

/** @addtogroup x37_pvr_deprecated */
/* @{ */
#define F_XPVR_LIVE_STRATEGY_USE_T1 F_XPVR_LIVE_STRATEGY_USE_TUNER /*!< @brief for backward compatibility - can specify any specific tuner now */
#define	F_XPVR_LIVE_TUNER_QUERY_ONLY F_XPVR_LIVE_RESERVED_1 /*!< @brief Querying whether live tuning can be performed. Replaced by calling XRCM_GetConflictHandle(). */

/* @} */

/** @addtogroup x37_client_deprecated */
/* @{ */
/* filter notifications by */
#define XCLIENT_MSG_FLAG_ALL  (0x01)	/*!< @brief Filter mask for notifications regarding all programs, replaced by #E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS. */
#define XCLIENT_MSG_FLAG_BOOKING_CLIENT_ONLY  (0x02)	/*!< @brief Filter mask for notifications on programs that were booked by this client, replaced by #E_XCLIENT_PROP_EVENT_MASK_PRIVATE_ITEMS. */

#define	F_XCLIENT_MSG_GROUP_CONFLICT_OCCURRED  (0x010000)	/*!< @brief Notify the client when a conflict occurs. Not needed with new @ref x37_rcm.  */
#define F_XCLIENT_MSG_GROUP_CONFLICT_RESOLVED  (0x020000)	/*!< @brief Notify the client when a conflict is resolved. Not needed with new @ref x37_rcm. */

#define E_XCLIENT_PROP_RESERVED_6 E_XCLIENT_PROP_RESERVED_5 /*!< @brief reserved for internal use */
/* @} */

/*****************************************************************************/
/* Deprecated functions section */

/* XCONFLICT functions - replaced by the RCM functions */
                                                                                                            /* \XRPC_OFF */

/*********************************************************************/
/** @addtogroup x37_conflict_deprecated */
/* @{ */

/*===========================================================================*/
/** @brief Checks if a conflict of the specified type exists for the program ID.
    @param[in] prog_id       The program ID that poses a conflict.
    @param[in] type     Specifies the type of conflict to check
    @param[out] pExists Whether the conflict exists.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCONFLICT_Check(
            _in_  XPROGRAM_ID prog_id ,
            _in_  XCONFLICT_TYPE type ,
            _out_ XBOOL       *pExists                    /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Opens a conflict resolution session.
    @param[out] pConHandle A handle to the conflict object.
    @param[in] prog_id   The program ID that poses a conflict.
    @param[in] type        Specifies the type of conflict involved
    @param[in] sort        Specifies the sort order of the programs in the conflict catalog
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCONFLICT_Close()
*/
PUBFUNC XSTATUS XCONFLICT_Open(_out_ XCONHANDLE  *pConHandle                   /* \XRPC OUT */,
            _in_ XPROGRAM_ID   prog_id,
            _in_ XCONFLICT_TYPE   type,
            _in_ XSORT_FUNC_TYPE sort);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Closes a conflict resolution session and frees
                its allocated resources.
    @param[in] conHandle A handle to the conflict object.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCONFLICT_Open()
*/
PUBFUNC XSTATUS XCONFLICT_Close(_in_ XCONHANDLE conHandle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns whether an open conflict has been resolved.
    @param[in] conHandle          A handle to the conflict object.
    @param[out] pConflictResolved has the conflict been resolved or not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCONFLICT_IsResolved(_in_ XCONHANDLE conHandle,
                                     _out_ XBOOL *pConflictResolved                   /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the catalog of programs that conflicts with the program that initiated the conflict.
    @param[in] conHandle        A handle to the conflict object.  {HANDLE}
    @param[out] pCatHandle	   	 Catalog of the conflicting programs
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCONFLICT_GetCatalog(_in_ XCONHANDLE conHandle,
                                     _out_ XCATHANDLE *pCatHandle                   /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the program that initiated the conflict.
    @param[in] conHandle        A handle to the conflict object.  {HANDLE}
    @param[out] pProg_id	   	 The program that initiated the conflict
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCONFLICT_GetProgramId (_in_ XCONHANDLE conHandle,
                                        _out_ XPROGRAM_ID *pProg_id                    /* \XRPC OUT */ );
/*==========================================================================*/
/* @} */

/* XPVR functions */
/** @addtogroup x37_pvr_deprecated */
/* @{ */

/* connection info functions - merged into the single function - XPVR_GetXconnInfo */

/*===========================================================================*/
/** @brief Retrieves the current streaming status on the given xconnection.
    @param[in] connection   Unique handle that identifies this request.
    @param[out] pStream     Pointer to the current streaming status.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	Replaced by XPVR_GetXconnInfo().
*/
XSTATUS XPVR_GetCurrentStream (
            _in_  XCONNECTION    connection ,
            _out_ XPVR_STREAM_STATUS *pStream                    /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the program ID of the item associated with the specified handle.
    @param[in] connection   The unique handle that identifies this request.
    @param[out] pProg_id    The program ID of the item associated with this handle.
                          (#XPROGRAM_ID_ILLEGAL if none).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_GetXconnProgramId()

	Replaced by XPVR_GetXconnInfo().
*/
XSTATUS XPVR_GetProgramId (
            _in_  XCONNECTION connection,
            _out_ XPROGRAM_ID *pProg_id                    /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the #XCONNID associated with the specified xconnection.
    @param[in] connection   The given xconnection
    @param[out] pConn_id    The #XCONNID associated with the specified xconnection.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_GetXconnConnId()

	Replaced by XPVR_GetXconnInfo().
*/
XSTATUS XPVR_GetConnId(
            _in_  XCONNECTION connection,
            _out_ XCONNID     *pConn_id                    /* \XRPC OUT */ );
/*==========================================================================*/

/*============================================================================*/
/** @brief Retrieves middleware-specific connection information, such as the PMT handle for a specified recording.
    @param[in]		connection The xconnection to query.
	@param[out]		pMW_xconn_info A descriptor containing middleware-specific information.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_QueryStreamComponent()

	Replaced by XPVR_GetXconnInfo().
*/
XSTATUS XPVR_QueryMWInfo (
            _in_  XCONNECTION  connection,
            _out_ MW_XCONN_INFO *pMW_xconn_info                  /* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Queries information regarding the xconnection.
	@param[in] connection The XConnection to query on.
	@param[out] pXcon_info Information regarding the xconnection.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	Replaced by XPVR_GetXconnInfo().
*/
XSTATUS XPVR_GetXconnectionInfo (_in_ XCONNECTION connection, _out_ XPVR_XCON_INFO *pXcon_info);
/*===========================================================================*/

/* live viewing function - replaced by XPVR_StartLive */
/*===========================================================================*/
/** @brief Performs configuration for live viewing.
    @param[in] pSrc   		   Reference for the event or service to be viewed.
    @param[in] pDest    		   Reference for the destination where the event will be viewed.
    @param[in] action   		   The action XTV Services is expected to take for this live viewing request.
							This action is a bit mask of #XPVR_LIVE_TUNER values.
    @param[in] strategy 		   The strategy XTV Services should apply to this live viewing request.
								This strategy is a bit mask of #XPVR_LIVE_STRATEGY values.
    @param[in] priority 		   The priority assigned to this live viewing request, to be used in cases of conflict.
    @param[out] pLive_handle	  Pointer to the unique handle that identifies this viewing if live viewing was initiated.
    @param[out] pConflict_prog_id	  	If the return status is #XSTATUS_TUNER_CONFLICT, the value
								of the program ID that may be used for opening a conflict session. Otherwise,
								this value is #XPROGRAM_ID_ILLEGAL.
    @return #XSTATUS_OK                Upon successful completion.
    @return #XSTATUS_OK_TUNER_CHANGED 	Tuners have been switched due to a live viewing request for the same service as the current
  									live viewing and the #F_XPVR_LIVE_TUNER_NO_RETUNE was set.
    @return #XSTATUS_OK_NO_RETUNE  	A request with the action #F_XPVR_LIVE_TUNER_NO_RETUNE can be executed using the current live viewing tuner.
    @return #XSTATUS_TUNER_CONFLICT 	The request cannot be handled due to lack of available tuners.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_StopLiveViewing(), #E_XPVR_NOTIFY_START_LIVE

	This function is asynchronous,
	therefore the notify function is called when the request is completed.
	Replaced by XPVR_StartLive().
*/
XSTATUS XPVR_ConfigLiveViewing(
            _in_  XLOCATOR 		*pSrc                      /* \XRPC IN */,
            _in_  XLOCATOR 		*pDest                     /* \XRPC IN */,
            _in_  XULONG          	action,
            _in_  XULONG          	strategy,
            _in_  XPRIORITY       	priority,
            _out_ XCONNECTION           *pLive_handle                  /* \XRPC OUT */,
	    _out_ XPROGRAM_ID		*pConflict_prog_id             /* \XRPC OUT */ );
/*==========================================================================*/

                                                                                                                                 /* \XRPC_OFF */
/* review buffer functions - replaced by XPVR_RB functions */
/*===========================================================================*/
/** @brief Initiates a review buffer recording.
 				This function is asynchronous, therefore the notify function is called when the request is completed.
				Replaced by XPVR_RB_StartReviewBuffer().
    @param[in] pSrc   		   Reference for the event on which to start recording the review buffer, i.e. the current event
 * 							on the service.
    @param[out] pRb_rec_xconn	  The unique handle that identifies the review buffer recording.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_StopReviewBuffer(), #E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD
*/
XSTATUS XPVR_StartReviewBuffer (
		_in_ XLOCATOR *pSrc                               /* \XRPC IN */,
		_out_ XCONNECTION *pRb_rec_xconn                  /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Stops a review buffer recording.
    @param[in] pSrc	  The reference to the service on which the review buffer is recording.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_StartReviewBuffer(), #E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD

	This function is asynchronous, therefore the notify function is called when the request is completed.
 	Replaced by XPVR_RB_StopReviewBuffer().
  	@note This call will only stop the recording of the review buffer, but it will not stop the playback of the review buffer file.
*/
XSTATUS XPVR_StopReviewBuffer (_in_ XLOCATOR *pSrc                      /* \XRPC IN */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns information regarding the current review buffer recording.
    @param[in] pSrc    			   The reference to the service on which a review buffer is recording.
    @param[out] pReview_Buffer_id	  The identifier of the program currently recording on the specified review buffer.
    @param[out] pRb_rec_xconn		  The unique handle that identifies the review buffer recording for the specified review buffer.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_GetSaveRB_NumItems(), XPVR_IsInReviewBufferDepth()

	Replaced by XPVR_RB_GetReviewBufferInfo().
*/
XSTATUS XPVR_GetReviewBufferInfo (
		_in_ XLOCATOR *pSrc                                     /* \XRPC IN */,
		_out_ XPROGRAM_ID *pReview_Buffer_id                    /* \XRPC OUT */,
		_out_ XCONNECTION *pRb_rec_xconn                        /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the total number of events within a review buffer recording, and the number of events that need to be saved.
    @param[in] pSrc    			   The reference to the service on which the review buffer is recording.
    @param[out] pSaveRB_NumItems	  The number of events that are to be saved from the review buffer recording.
    @param[out] pTotalRB_NumItems	  The total number of events in the review buffer recording.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_GetReviewBufferInfo(), XPVR_IsInReviewBufferDepth()

	Replaced by XPVR_RB_GetReviewBufferInfo().
*/
XSTATUS XPVR_GetSaveRB_NumItems (
		_in_ XLOCATOR *pSrc                              /* \XRPC IN */,
		_out_ XULONG *pSaveRB_NumItems                   /* \XRPC OUT */,
		_out_ XULONG *pTotalRB_NumItems                  /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Starts playback of the specified review buffer recording from XTV Services.
    @param[in] play_dest     		  The destination of the playback.
    @param[in] pSrc    			  The reference to the service on which the review buffer is recording.
    @param[in] speed         		  The speed at which to start playing the review buffer recording.
The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed.
    @param[in] origin        		  The point from which the position_in_ms is derived.
    @param[in] position_in_ms		  The offset from which to play (in milliseconds).
    @param[out] pRb_play_xconn  	 The unique handle that identifies this playback request.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_StopPlay(), XPVR_StartPlayEx(), #E_XPVR_NOTIFY_START_PLAY

 	This function is asynchronous, therefore the notify function is called when the request is completed.
 	Replaced by XPVR_RB_StartPlayReviewBuffer().
  	@note In order to maintain the conflict functionality, XTV Services internally requests live viewing with #F_XPVR_LIVE_TUNER_ALLOCATE
  	turned on. It is the responsibility of the application to close this live viewing request when leaving the channel.
*/
XSTATUS XPVR_StartPlayReviewBuffer(
			_in_  XLOCATOR 		  *play_dest                   /* \XRPC IN */,
			_in_  XLOCATOR 		  *pSrc                  /* \XRPC IN */,
            _in_  XLONG            speed,
            _in_  XPOSITION_OFFSET origin,
            _in_  XLONG            position_in_ms,
                        _out_ XCONNECTION         *pRb_play_xconn                             /* \XRPC OUT */ );
/*==========================================================================*/


                                                                                                                                 /* \XRPC_ON */
/*===========================================================================*/
/** @brief Checks if the xconnection is a connection used by the review buffer for recording or for playback.
    @param[in] xcon  The xconnection to check
	@param[out] pIsUsed XTRUE if the xconnection is part of the review buffer xconnections, XFALSE otherwise.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XPVR_IsXconUsedByReviewBuffer (_in_ XCONNECTION	xcon,
                                               _out_ XBOOL *pIsUsed                   /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Starts playing the specified event from XTV Services.
    @param[in] prog_id         The identifier of the program to be played.
    @param[in] pDest    		  Reference for the destination where the event will be viewed.
    @param[in] speed           The speed at which to start playing the program.
The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed.
    @param[in] origin          The point from which the position_in_ms is derived.
    @param[in] position_in_ms  The offset from which to play (in milliseconds).
    @param[in] stop_mode       How the video is to be handled when the previous streaming is stopped (e.g. freezing the last frame).
    @param[out] pPlay_handle   Pointer to the unique handle that identifies this play request.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_StopPlay(), XPVR_RB_StartPlayReviewBuffer(), #E_XPVR_NOTIFY_START_PLAY

	This function is asynchronous, therefore the notify function is called
    when the request is completed.
	Replaced by XPVR_StartPlayEx().
*/
XSTATUS XPVR_StartPlay(
            _in_  XPROGRAM_ID      prog_id,
            _in_  XLOCATOR 	   *pDest                                /* \XRPC IN */,
            _in_  XLONG            speed,
            _in_  XPOSITION_OFFSET origin,
            _in_  XLONG            position_in_ms,
            _in_  XSTOP_MODE       stop_mode,
            _out_ XCONNECTION      *pPlay_handle                         /* \XRPC OUT*/ );
/*==========================================================================*/

/* @} */

/* XUTIL functions */
/** @addtogroup x37_util_deprecated */
/* @{ */
/*===========================================================================*/
/** @brief Causes XTV Services to free all catalog handles and stop the current
 				playback and review buffer.
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	This function can be used as a recovery action if the application crashes.
	Replaced by XPVR_FindXconnByDest() that can be used by the application for doing its own cleanup actions.
*/
PUBFUNC XSTATUS XUTIL_Restart(void);
/*==========================================================================*/

/* @} */

#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_GEN_H_ */

