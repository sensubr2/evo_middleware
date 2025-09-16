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
 \Purpose: Common part of XTT037 interface for XTV Services
\*****************************************************************************/

#ifndef _X37_COMMON_H_
#define _X37_COMMON_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"  /* general type information */
#include "xtvser_comp_ids.h"   /* component ids to be used in error codes generation */
#include "x37_common_version.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/** @addtogroup xtv_general_defs */
/* @{ */
/*****************************************************************************/

/* @} */


/*****************************************************************************/
/** @addtogroup x37_module_numbers */
/* @{ */
/* Definitions below are deprecated and kept here for backwards compatibility. */
#define _XINFO_MODULE      (5)        /*!< @brief   xinfo module. */
#define _XRIPC_MODULE			(21)    /*!< @brief   XRIPC module. */
#define _XRIPC_BRIDGE_MODULE		(22)  /*!< @brief   XRIPC_BRIDGE module. */
#define _XQUOTA_MODULE		(26)         /*!< @brief   XQUOTA module. */
#define _CACONVERT_MODULE	(27)         /*!< @brief   CACONVERT module. */
#define _XKEYWORDS_MODULE (31)           /*!< @brief   XKEYWORDS module. */
#define _XCATALOG_MODULE      (_COMP_ID_XCATALOG)        /*!< @brief   catalog module. */
#define _PVR_MODULE      (_COMP_ID_XPVR)        /*!< @brief   PVR module. */
#define _XCLIENT_MODULE      (_COMP_ID_XCLIENT)        /*!< @brief   XCLIENT module. */
/* @} */



/*****************************************************************************/
/** @addtogroup xtv_error_codes */
/* @{ */
/* values up to 20 are reserved for general errors in xtvtypes.h */

#define XSTATUS_NO_SUCH_PROG          ((XSTATUS)21)   /*!< @brief The function failed because a DB entry was missing. */
#define XSTATUS_NO_MATCH              ((XSTATUS)23)   /*!< @brief The search function failed because it couldn't find a match as required. */
#define XSTATUS_HANDLE_FAIL           ((XSTATUS)25)   /*!< @brief The function failed because of handle related problems. */
#define XSTATUS_EVENT_FAIL            ((XSTATUS)27)   /*!< @brief The function failed because of problem in event params. */

#define XSTATUS_PROGRAM_EXIST         ((XSTATUS)30) /*!< @brief The function failed because the program already exists in the catalog. */
#define XSTATUS_NULL_POINTER          ((XSTATUS)36) /*!< @brief The function failed because an unexpected null pointer was given as a patameter. */

#define XSTATUS_INVALID_PARAMS        ((XSTATUS)41) /*!< @brief The function failed because it was given invalid parameters*/
#define XSTATUS_INVALID_HANDLE        ((XSTATUS)42) /*!< @brief The function failed because it was given an invalid handle*/
#define XSTATUS_PROGRAM_NOT_SUPPORTED ((XSTATUS)43) /*!< @brief The function failed because it was given a program for which the function isn't supported. */
#define XSTATUS_OVER_SIZE             ((XSTATUS)45) /*!< @brief The function failed because it overflowed a maximum limit. */

#define XSTATUS_NO_SUCH_INDEX         ((XSTATUS)51) /*!< @brief The function failed because it was accessing an index which is out of bounds*/
#define XSTATUS_NO_SEMAPHORE          ((XSTATUS)52) /*!< @brief The function failed because it failed to create a semaphore. */
#define XSTATUS_LIST_FULL             ((XSTATUS)53) /*!< @brief The function failed because it attempts inserting an object to a full list. */
#define XSTATUS_SENT_MSG_FAILED       ((XSTATUS)55) /*!< @brief The function failed because it failed sending message*/

#define XSTATUS_TIME_NOT_AVAILABLE      ((XSTATUS)61) /*!< @brief The function failed because it is accessing a time related
														information when time is not available in the system. */
#define XSTATUS_TUNE_INFO_NOT_AVAILABLE ((XSTATUS)62) /*!< @brief The function failed because it is accessing an over-the-air related
														information when such information is not available in the system. */
#define XSTATUS_OUT_OF_RANGE		((XSTATUS)90)   /*!< @brief The function failed because it was referring to a value that is out of range. */


#define XSTATUS_INIT_FAILURE 109 /*!< @brief The function failed because initialization failed. */

#define XSTATUS_SYSTEM_FAILURE 110 /*!< @brief The function failed because a system function call failed. */

#define XSTATUS_NOT_LOCKED 111 /*!< @brief The function failed because a Lock function was not called, did no succeed or unlock function finished succesfully. */

#define XSTATUS_NOT_RUNNING 112 /*!< @brief The function failed because an object does not run. */

#define XSTATUS_INCOMPATIBLE 113 /*!< @brief The function failed because incompatible value is supplied. */

/* error statuses for PDL and mediashare (home network playback) */
#define XSTATUS_IP_IMPORT_BAD_FILE		((XSTATUS)120) /*!< @brief The function failed because of bad NFF file (version, bad syntax or semantics)*/
#define XSTATUS_IP_USER_ABORT		((XSTATUS)121) /*!< @brief The function failed because application requested abort of transaction*/
#define XSTATUS_IP_ERR_ACCESS_FORBIDDEN    ((XSTATUS)122) /*!< @brief The function failed because server refused to fulfill the request */
#define XSTATUS_IP_ERR_BAD_REQUEST      	((XSTATUS)123) /*!< @brief The function failed because server has not understood the request because of malformed syntax */
#define XSTATUS_IP_ERR_NAME_LOOKUP_FAILED 	((XSTATUS)124) /*!< @brief The function failed because name lookup failed*/
#define XSTATUS_IP_ERR_NO_DATA 		((XSTATUS)125) /*!< @brief The function failed because no more data*/
#define XSTATUS_IP_ERR_PROTO_ERROR 	((XSTATUS)126) /*!< @brief The function failed because an HTTP protocol error occurred*/
#define XSTATUS_IP_ERR_CONNECTION_ERROR 	((XSTATUS)127) /*!< @brief The function failed because of a problem with making a socket connection*/
#define XSTATUS_IP_ERR_TCP_ERROR 		((XSTATUS)128) /*!< @brief The function failed because TCP error*/
#define XSTATUS_IP_ERR_CONTENT_GONE 	((XSTATUS)129) /*!< @brief The function failed because content moved to another URI*/
#define XSTATUS_IP_ERR_CONTENT_NOT_FOUND   ((XSTATUS)130) /*!< @brief The function failed because server has not found the requested URI*/
#define XSTATUS_IP_ERR_INVALID_URL         ((XSTATUS)131) /*!< @brief The function failed because of invalid URL*/
#define XSTATUS_IP_ERR_OBJECT_REDIRECTED   ((XSTATUS)132) /*!< @brief The function failed because the response to the request should be found under a different URI*/
#define XSTATUS_IP_ERR_INTERNAL 		((XSTATUS)133) /*!< @brief The function failed because of internal error */
#define XSTATUS_IP_ERR_SERVER_ERROR 	((XSTATUS)134) /*!< @brief The function failed because of an error at server */
#define XSTATUS_IP_ERR_UNSPECIFIED 	((XSTATUS)135) /*!< @brief The function failed because of some unspecified error */
#define XSTATUS_IP_ERR_IP_NETWORK_DOWN 	((XSTATUS)136) /*!< @brief The function failed because no IP network */
#define XSTATUS_IP_ERR_CONNECTION_REFUSED 	((XSTATUS)137) /*!< @brief The function failed because connection refused by server */
#define XSTATUS_IP_ERR_CA_BAD_CARD         ((XSTATUS)139) /*!< @brief The function failed because signing the NMT114 packets are not correct */
#define XSTATUS_IP_ERR_CA_CONTENT_ERROR     ((XSTATUS)140) /*!< @brief The function failed because CA content error */
#define XSTATUS_IP_ERR_CA_CONTENT_NOT_FOUND ((XSTATUS)141) /*!< @brief The function failed because missing OECMs at PAS*/
#define XSTATUS_IP_ERR_CA_INTERNAL          ((XSTATUS)142) /*!< @brief The function failed because the answer is with wrong signature */
#define XSTATUS_IP_ERR_SMARTCARD_ERROR	((XSTATUS)143) /*!< @brief The function failed because can not convert packet*/
#define XSTATUS_IP_ERR_FILE_ERROR	((XSTATUS)144) /*!< @brief The function failed because a file operation (write/read/other)failed*/
#define XSTATUS_IP_FATAL_DOWNLOAD_ERROR ((XSTATUS)145) /*!< @brief The function failed because of a general error*/
#define XSTATUS_IP_ERR_REQUEST_TIMEOUT ((XSTATUS)146) /*!< @brief when the server is taking too long to serve the request. */
#define XSTATUS_IP_ERR_REQUEST_OUT_OF_RANGE ((XSTATUS)147) /*!< @brief when the server can't supply a portion of the file the client asked for - eg: HTTP status 416 */
#define XSTATUS_FILE_ERR_METADATA_WRONG_EVENT ((XSTATUS)148)  /*!< @brief The function failed because of  metadata in file "nff" has wronge event*/
#define XSTATUS_FILE_ERR_METADATA_WRONG_PACKET ((XSTATUS)149) /*!< @brief The function failed because of metadata in file "nff" has wrong packet number */
#define XSTATUS_FILE_ERR_METADATA_WRONG_TIME ((XSTATUS)150) /*!< @brief The function failed because a metadata in file "nff" has wrong time*/
#define XSTATUS_FILE_ERR_METADATA_OUT_OF_ORDER ((XSTATUS)151) /*!< @brief The function failed because a metadata in file "nff" has out of order packet number (or time)*/
#define XSTATUS_FILE_ERR_METADATA_MISSING_EVENT ((XSTATUS)152) /*!< @brief The function failed because of metadata in file "nff" has missing event  */
#define XSTATUS_FILE_ERR_METADATA_UNEXPECTED_EVENT ((XSTATUS)153) /*!< @brief The function failed because of metadata in file "nff" has unexpected event*/
#define XSTATUS_FILE_ERR_METADATA_INVALID_PARAM ((XSTATUS)154) /*!< @brief The function failed because of invalid value of one of the fields of the NFF file parameter*/
#define XSTATUS_IP_ERR_CA_SCRAMBLING_INFO ((XSTATUS)155) /*!<@brief The funciton failed because the Asset's clear content status from OIG and the ECM info in NFF file are not matching */
#define XSTATUS_TIMEOUT_ERROR ((XSTATUS)156) /*!<@brief The funciton failed because the time it took exceeded allotted time */
#define XSTATUS_CONTENT_NOT_AVAILABLE ((XSTATUS)157) /*!< @brief The function falied because the file is in external disk and the eHDD is not connected*/
#define XSTATUS_EHDD_NOT_ENABLED ((XSTATUS)158) /*!< @brief The function failed because the external disk entitlement bit is not enabled*/
#define XSTATUS_TRANSCODE_ERR_SOURCE_NOT_FOUND ((XSTATUS)159) /*!< @brief transcode failed due to source file not found */
#define XSTATUS_TRANSCODE_ERR_SOURCE_FAILED ((XSTATUS)160) /*!< @brief transcode failed due to source failed either not recorded or downloaded*/
#define XSTATUS_TRANSCODE_ERR_NO_PROGRAM_INFO ((XSTATUS)161) /*!< @brief  transcode failed due to PMT couldn't be found */
#define XSTATUS_TRANSCODE_ERR_CONTENT_NOT_AUTHORISED ((XSTATUS)162) /*!< @brief  transcoding is not allowed on source (informed through UCCS) */
#define XSTATUS_TRANSCODE_ERR_DRM_LICENSE_LOCALIZATION_ERROR ((XSTATUS)163) /*!< @brief  transcode failed due  license generation failed */
#define XSTATUS_TRANSCODE_ERR_LICENSE_CONTENT_NOT_ENTITLED ((XSTATUS)164) /*!< @brief  transcode failed due to source content not entitled */
#define XSTATUS_TRANSCODE_ERR_DRM_LICENSE_PLAYBACK_NOT_ALLOWED ((XSTATUS)165) /*!< @brief playback is not allowed*/
#define XSTATUS_TRANSCODE_ERR_LICENSE_CONTENT_EXPIRED ((XSTATUS)166) /*!< @brief  transcode failed due to  source content expired */
#define XSTATUS_TRANSCODE_ERR_DRM_LICENSE_TEMPLATE_INVALID ((XSTATUS)167) /*!< @brief  transcode failed due to license template error  */
#define XSTATUS_TRANSCODE_ERR_DRM_LICENSE_TEMPLATE_MISSING ((XSTATUS)168) /*!< @brief  transcode failed due to license template missing  */
#define XSTATUS_TRANSCODE_ERR_DISK_READ_FAILED ((XSTATUS)169)  /*!< @brief  transcode failed due to disk read operation failed  */
#define XSTATUS_TRANSCODE_ERR_DISK_WRITE_FAILED ((XSTATUS)170) /*!< @brief  transcode failed due to  disk write operation failed  */
#define XSTATUS_TRANSCODE_ERR_DEVICE_FAILED ((XSTATUS)171) /*!< @brief  transcode failed due to hardware errors  */
#define XSTATUS_TRANSCODE_ERR_MW_SHUTDOWN ((XSTATUS)172) /*!< @brief  transcode failed due to MW shutdown  */
#define XSTATUS_TRANSCODE_ERR_DECODER_UNAVAILABLE ((XSTATUS)173)  /*!< @brief transcode suspended due to decoder unavailable.. */
#define	XSTATUS_TRANSCODE_ERR_USER_REQUESTED ((XSTATUS)174) /*!< @brief transcode suspended due to user request.. */
#define XSTATUS_TRANSCODE_ERR_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE ((XSTATUS)175) /*!< @brief transcode suspended due to software update.. */

/* Abr vod download error code mapping */
#define XSTATUS_AUTH_TOKEN_FETCH_IP_HTTP_BAD_REQUEST ((XSTATUS)176)
#define XSTATUS_AUTH_TOKEN_FETCH_IP_ACCESS_DENIED ((XSTATUS)177)
#define XSTATUS_AUTH_TOKEN_FETCH_IP_CONTENT_NOT_FOUND ((XSTATUS)178)
#define XSTATUS_AUTH_TOKEN_FETCH_IP_SERVER_ERROR ((XSTATUS)179)
#define XSTATUS_AUTH_TOKEN_FETCH_IP_HTTP_REQUEST_TIMED_OUT ((XSTATUS)180)
#define XSTATUS_AUTH_TOKEN_FETCH_IP_ERROR_UNSPECIFIED ((XSTATUS)181)

#define XSTATUS_PROV_FETCH_IP_HTTP_BAD_REQUEST ((XSTATUS)182)
#define XSTATUS_PROV_FETCH_IP_ACCESS_DENIED ((XSTATUS)183)
#define XSTATUS_PROV_FETCH_IP_CONTENT_NOT_FOUND ((XSTATUS)184)
#define XSTATUS_PROV_FETCH_IP_SERVER_ERROR ((XSTATUS)185)
#define XSTATUS_PROV_FETCH_IP_HTTP_REQUEST_TIMED_OUT ((XSTATUS)186)
#define XSTATUS_PROV_FETCH_IP_ERROR_UNSPECIFIED ((XSTATUS)187)

#define XSTATUS_KEY_UPDATE_CDM_ERR_TYPE_ERROR ((XSTATUS)188)
#define XSTATUS_KEY_UPDATE_CDM_ERR_NOT_SUPPORTED ((XSTATUS)189)
#define XSTATUS_KEY_UPDATE_CDM_ERR_INVALID_STATE ((XSTATUS)190)
#define XSTATUS_KEY_UPDATE_CDM_ERR_NEED_DEV_CERT ((XSTATUS)191)
#define XSTATUS_KEY_UPDATE_CDM_ERR_SESS_NOT_FOUND ((XSTATUS)192)
#define XSTATUS_KEY_UPDATE_CDM_ERR_NO_KEY ((XSTATUS)193)
#define XSTATUS_KEY_UPDATE_CDM_ERR_RANGE_ERR ((XSTATUS)194)
#define XSTATUS_KEY_UPDATE_CDM_ERR_UNEXPECTED_ERR ((XSTATUS)195)

#define XSTATUS_PROV_UPDATE_CDM_ERR_TYPE_ERROR ((XSTATUS)196)
#define XSTATUS_PROV_UPDATE_CDM_ERR_NOT_SUPPORTED ((XSTATUS)197)
#define XSTATUS_PROV_UPDATE_CDM_ERR_INVALID_STATE ((XSTATUS)198)
#define XSTATUS_PROV_UPDATE_CDM_ERR_NEED_DEV_CERT ((XSTATUS)199)
#define XSTATUS_PROV_UPDATE_CDM_ERR_SESS_NOT_FOUND ((XSTATUS)200)
#define XSTATUS_PROV_UPDATE_CDM_ERR_NO_KEY ((XSTATUS)201)
#define XSTATUS_PROV_UPDATE_CDM_ERR_RANGE_ERR ((XSTATUS)202)
#define XSTATUS_PROV_UPDATE_CDM_ERR_UNEXPECTED_ERR ((XSTATUS)203)

#define XSTATUS_LIC_FETCH_BAD_REQUEST ((XSTATUS)204)
#define XSTATUS_LIC_FETCH_INVALID_TOKEN ((XSTATUS)205)
#define XSTATUS_LIC_FETCH_EXPIRED_TOKEN ((XSTATUS)206)
#define XSTATUS_LIC_FETCH_INVALID_ACTIVATION_CHALLENGE ((XSTATUS)207)
#define XSTATUS_LIC_FETCH_INVALID_IDENTITY_TOKEN ((XSTATUS)208)
#define XSTATUS_LIC_FETCH_EXPIRED_IDENTITY_TOKEN ((XSTATUS)209)
#define XSTATUS_LIC_FETCH_NOT_ENTITLED ((XSTATUS)210)
#define XSTATUS_LIC_FETCH_IP_ERRROR_UNSPECIFIED ((XSTATUS)211)

#define XSTATUS_KEY_GENERATION_ERR ((XSTATUS)212)
#define XSTATUS_DECRYPTER_CREATION_ERR ((XSTATUS)213)

/* @} */

/*****************************************************************************/
/* XTV Services notifications section */
/** @addtogroup x37_notify_types */
/* @{ */

/** @brief Notification types used for sending notifications to clients of XTV Services. */
typedef int XNOTIFY_TYPE;

#define     E_XNOTIFY_TYPE_EXTERNAL_FIRST ((XNOTIFY_TYPE)300) /*!< @brief Start the range of external messages */

#define 	E_XPVR_NOTIFY_RANGE_START   ((XNOTIFY_TYPE)301) /*!< @brief Start the PVR notifications range */
#define 	E_XPVR_NOTIFY_RANGE_END   ((XNOTIFY_TYPE)349) /*!< @brief End the PVR notifications range */

#define 	E_XRCM_NOTIFY_RANGE_START   ((XNOTIFY_TYPE)352) /*!< @brief Start the RCM notifications range */
#define 	E_XRCM_NOTIFY_RANGE_END   ((XNOTIFY_TYPE)359) /*!< @brief End the RCM notifications range */

#define 	E_XCATALOG_NOTIFY_RANGE_START   ((XNOTIFY_TYPE)360) /*!< @brief Start the CATALOG notifications range */
#define 	E_XCATALOG_NOTIFY_RANGE_END   ((XNOTIFY_TYPE)384) /*!< @brief End the CATALOG notifications range */

#define 	E_XSETUP_NOTIFY_RANGE_START   ((XNOTIFY_TYPE)385) /*!< @brief Start the XSETUP notifications range */
#define 	E_XSETUP_NOTIFY_RANGE_END   ((XNOTIFY_TYPE)386) /*!< @brief End the XSETUP notifications range */
    /* xpush notifications */
#define 	E_XPUSH_NOTIFY_READY ((XNOTIFY_TYPE)387)		/*!< @brief Xpush initialized and is ready for use.
													 @id No additional information.
												 	 @payload No additional information
									   	 			 @group #F_XCLIENT_MSG_GROUP_XPUSH_EVENTS  */

#define 	E_XDEVICE_MANAGER_NOTIFY_RANGE_START   ((XNOTIFY_TYPE)388) /*!< @brief Start the Device Manager notifications range */
#define 	E_XDEVICE_MANAGER_NOTIFY_RANGE_END   ((XNOTIFY_TYPE)394) /*!< @brief End the Device Manager  notifications range */

#define 	E_XUTIL_NOTIFY_RANGE_START   ((XNOTIFY_TYPE)395) /*!< @brief Start the XUTIL notifications range */
#define 	E_XUTIL_NOTIFY_RANGE_END   ((XNOTIFY_TYPE)399) /*!< @brief End the XUTIL notifications range */

#define 	E_XCLIENT_NOTIFY_RANGE_START   ((XNOTIFY_TYPE)400) /*!< @brief Start the XCLIENT notifications range */
#define 	E_XCLIENT_NOTIFY_RANGE_END   ((XNOTIFY_TYPE)404) /*!< @brief End the XCLIENT notifications range */

#define 	E_XINIT_NOTIFY_RANGE_START   ((XNOTIFY_TYPE)405) /*!< @brief Start the XINIT notifications range */
#define 	E_XINIT_NOTIFY_RANGE_END   ((XNOTIFY_TYPE)409) /*!< @brief End the XINIT notifications range */

#define 	E_XQUOTA_NOTIFY_RANGE_START   ((XNOTIFY_TYPE)410) /*!< @brief Start the XQUOTA notifications range */
#define 	E_XQUOTA_NOTIFY_RANGE_END   ((XNOTIFY_TYPE)414) /*!< @brief End the XQUOTA notifications range */

#define 	E_IXTV_NOTIFY_RANGE_START   ((XNOTIFY_TYPE)420) /*!< @brief Start the IXTV notifications range */
#define 	E_IXTV_NOTIFY_RANGE_END   ((XNOTIFY_TYPE)429) /*!< @brief End the IXTV notifications range */

#define 	E_XCLIENT_EXT_NOTIFY_RANGE_START   ((XNOTIFY_TYPE)430) /*!< @brief Start the XCLIENT notifications range */
#define 	E_XCLIENT_EXT_NOTIFY_RANGE_END   ((XNOTIFY_TYPE)434) /*!< @brief End the XCLIENT notifications range */

	/* Reserved range for OCP-EPG notifications. !!! numbers are not to be changed without confirmation of all relevant
	 epg and ocp teams. Range definition is not part of 37 doc, so it doesn't go into Doxygen. */
#define 	E_OCP_NOTIFY_RESERVED_RANGE_START ((XNOTIFY_TYPE)480)  /* Start the OCP notifications range */
#define 	E_OCP_NOTIFY_RESERVED_RANGE_END ((XNOTIFY_TYPE)499)   /* End the OCP notifications range */

#define 	E_XPUSH_NOTIFY_ADDED	((XNOTIFY_TYPE)500)	/* Notifications when a signup is added   */
#define 	E_XPUSH_NOTIFY_DELETED	((XNOTIFY_TYPE)501) /* Notifications when a signup is deleted */
#define 	E_XTAG_NOTIFY_ADDED     ((XNOTIFY_TYPE)502)
#define 	E_XTAG_NOTIFY_DELETE     ((XNOTIFY_TYPE)503)
#define 	E_XTAG_NOTIFY_PROP_UPDATED    ((XNOTIFY_TYPE)504)

#define E_eHDD_ACTIVITY_NOTIFY_RANGE_START ((XNOTIFY_TYPE)505)  /* Start the eHDD activation/de-activation notifications range */
#define E_eHDD_ACTIVITY_NOTIFY_RANGE_END ((XNOTIFY_TYPE)510)  /* Start the eHDD activation/de-activation notifications range */
#define E_XPUSH_NOTIFY_DELETED_TRANSCODE  ((XNOTIFY_TYPE)511) /* Notifications when a series transcode profile is deleted  */
#define E_XPUSH_NOTIFY_SIGNUP_UPDATED  ((XNOTIFY_TYPE)512)       /* Notifications when a Signup group members are delted or added  in catalog*/
#define E_XPUSH_NOTIFY_PROP_PROPAGATED  ((XNOTIFY_TYPE)513)       /* Notifications when a Signup property is propagated to catalog
																	Added for PCDB to update its Signup property Cache */

#define E_BDL_NOTIFY_REBOOK_ASSET ((XNOTIFY_TYPE)514) /* Notification to initate rebooking of ad asset from ASP/CRID */
#define E_BDL_NOTIFY_SCHEDULE_UPDATED ((XNOTIFY_TYPE)515) /* Notification to ATM that schedule information is updated for this bdl asset in xcatalog*/

       /* Reserved (global) range for notifications for external to XTV components.
	  For each external component, a range should be defined inside this global range. */
#define 	E_EXTERNAL_NOTIFY_RESERVED_RANGE_START ((XNOTIFY_TYPE)1000)  /* Start the EXTERNAL notifications range */
#define 	E_EXTERNAL_NOTIFY_RESERVED_RANGE_END ((XNOTIFY_TYPE)1999)   /* End the EXTERNAL notifications range */

#define 	E_EXTERNAL_MSP_NOTIFY_RANGE_START ((XNOTIFY_TYPE)1000)  /* Start the MSP notifications range (external component)*/
#define 	E_EXTERNAL_MSP_NOTIFY_RANGE_END ((XNOTIFY_TYPE)1049)   /* End the MSP notifications range (external component)*/

	/* NOTE: When adding new notifications, it is necessary to coordinate with EPG to avoid conflict of message types. */
#define 	E_XNOTIFY_TYPE_EXTERNAL_LAST ((XNOTIFY_TYPE)0x3FFF)  /* End of the XTV external messages range */

#define 	E_XNOTIFY_TYPE_UNDEF ((XNOTIFY_TYPE)0)  /*!< @brief Undefined value. */


/** @brief extra message parameter */
typedef union NOTIFY_RESULT_ {
    XCHAR  signed_char_val[4];  /*!< @brief 4 1-byte signed data */
    XUCHAR unsigned_char_val[4]; /*!< @brief 4 1-byte unsigned data */
    XSHORT  signed_short_val[2];  /*!< @brief 2 2-bytes signed data */
    XUSHORT unsigned_short_val[2]; /*!< @brief 2 2-bytes unsigned data */
    XLONG   signed_val;   /*!< @brief 4-bytes signed data */
    XULONG  unsigned_val; /*!< @brief 4-bytes unsigned data*/
} NOTIFY_RESULT;

/** @brief notification payload */
typedef struct XNOTIFY_PAYLOAD_ {
    XULONG identifier;  /*!< @brief Identifier for the message */
    XULONG reason;      /*!< @brief A value from the #XNOTIFY_TYPE enumeration */
    NOTIFY_RESULT result; /*!< @brief extra parameter - depends on the message type */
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
	E_XREC_ERR_REASON_RECORD_NEVER_ENDED			=6,	/*!< @brief Power off or crash in midst of recording, recovery process not initiated. */
	E_XREC_ERR_REASON_RESERVED_2 =7, /* reserved value*/
	E_XREC_ERR_REASON_PFR_FAILURE = 8, /*!< @brief Power off or crash in midst of recording, recovery process failed.*/
	E_XREC_ERR_REASON_TIMEOUT					=9,	/*!< @brief Notifications from the TV Core never arrived to stop a recording.*/
	E_XREC_ERR_REASON_TUNER_NOT_RELEASED			=10,/*!< @brief Failed to release the tuner during retry. This failure causes the recording
														  not to start as expected. */
	E_XREC_ERR_REASON_PFR_SUCCESS =11, /*!< @brief Power off or crash in midst of recording, recovery process finished successfuly. */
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
	E_XREC_ERR_VOD_401_UNAUTHORIZED = 46, /*!< @brief VOD RTSP ERR 401 RTSP Setup not authorized. */
	E_XREC_ERR_VOD_402_PAYMENT_REQUIRED = 47,  /*!< @brief VOD RTSP ERR 402. */
	E_XREC_ERR_VOD_404_NOT_FOUND = 48,    /*!< @brief VOD RTSP ERR 404 content not found; therefore, there is nothing playable.
										   This probably means that the primary asset (or the trailer) cannot be located. */
	E_XREC_ERR_VOD_414_URI_TOO_LONG = 49,  /*!< @brief VOD RTSP ERR 414 (Requested URI too large) – In current implementation,
											this error code denotes any error with the Delivery-uri. */
	E_XREC_ERR_VOD_451_INVALID_PARAMETER = 50, /*!< @brief VOD RTSP ERR 451 (Invalid parameter) e.g., invalid Client. */
	E_XREC_ERR_VOD_453_NO_BANDWIDTH = 51,  /*!< @brief VOD RTSP ERR 453 Not enough bandwidth. */
	E_XREC_ERR_VOD_457_INVALID_RANGE = 52,  /*!< @brief VOD RTSP ERR 457. */
	E_XREC_ERR_VOD_462_DESTINATION_UNREACH = 53, /*!< @brief VOD RTSP ERR 462 Destination unreachable. */
	E_XREC_ERR_VOD_UNEXPECTED_CLIENT_ERROR = 54,  /*!< @brief Any other error returned by SRM. */
	E_XREC_ERR_VOD_500_INTERNAL_SERVER_ERROR = 55, /*!< @brief VOD RTSP ERR 500. */
	E_XREC_ERR_VOD_501_NOT_IMPLEMENTED = 56,  /*!< @brief VOD RTSP ERR 501. */
	E_XREC_ERR_VOD_502_BAD_GATEWAY = 57,    /*!< @brief VOD RTSP ERR 502. */
	E_XREC_ERR_VOD_503_SERVICE_UNAVAILABLE = 58,  /*!< @brief VOD RTSP ERR 503. */
	E_XREC_ERR_VOD_504_GATEWAY_TIMEOUT = 59,  /*!< @brief VOD RTSP ERR 504. */
	E_XREC_ERR_VOD_505_RTSP_VERSION_NOT_SUPPORT = 60, /*!< @brief VOD RTSP ERR 505. */
	E_XREC_ERR_VOD_551_OPTION_NOT_SUPPORT = 61,  /*!< @brief VOD RTSP ERR 551. */
	E_XREC_ERR_VOD_UNEXPECTED_SERVER_ERROR = 62, /*!< @brief Any other VOD server error. */
	E_XREC_ERR_VOD_2401_TICKET_EXPIRED = 63,  /*!< @brief VOD RTSP ERR 2401. The VOD playback session has reached the time limit
											   defined by broadcaster. This is a warning that session teardown is imminent. However,
											   the STB has sufficient time to teardown the session gracefully. If the STB does
											   not do so, server shutdown will follow (Announce Event-Code 5403).*/
	E_XREC_ERR_VOD_4400_ERROR_READING_CONTENT = 64, /*!< @brief VOD RTSP ERR 4400 Error Reading Content Data :
													 the play out has stopped (from VOD server only). */
	E_XREC_ERR_VOD_5200_RESOURCE_UNAVAILABLE = 65, /*!< @brief VOD RTSP ERR 5200 Server Resources Unavailable: the play out
													has stopped (from SRM server only). */
	E_XREC_ERR_VOD_5402_CLIENT_TERMINATED = 66,  /*!< @brief VOD RTSP ERR 5402 Client Session Terminated: teardown has been
												  initiated by the server, the session is closed (from SRM server only). */
	E_XREC_ERR_VOD_5403_SERVER_SHUTDOWN = 67,   /*!< @brief VOD RTSP ERR 5403 Server Shutting Down: the play out has stopped, if
												 from SRM server, the session is closed. If from VOD server, the client must
												 issue a Teardown of the session. */
	E_XREC_ERR_VOD_5502_INTERNAL_SERVER_ERROR = 68, /*!< @brief VOD RTSP ERR 5502 Internal Server error: the play out has stopped.
													 The client must issue a Teardown of the session. (from either SRM server or VOD server). */
	E_XREC_ERR_VOD_UNEXPECTED_ANNOUNCE_CODE = 69,   /*!< @brief An ANNOUNCE code was received that is different from those in this list. */
	E_XREC_ERR_VOD_HEART_BEAT_TIMEOUT = 70,   /*!< @brief The VOD Server has not responded in time to a GET PARAMETER (heartbeat) request. */
	E_XREC_ERR_VOD_HEART_BEAT_ERROR = 71,  /*!< @brief The VOD Server has returned an error in response to a GET PARAMETER (heartbeat) request. */
	E_XREC_ERR_VOD_CA_INVALID_REQUEST_SIGNATURE = 72,  /*!< @brief For VOD connection - invalid request signature. */
	E_XREC_ERR_VOD_CA_CARD_PURCHASE_NOT_VALIDATED = 73,  /*!< @brief For VOD connection - purchase not validated. */
	E_XREC_ERR_VOD_CA_INTERNAL_ERROR_1 = 74, /*!< @brief For VOD connection - failure due to internal CA error. */
	E_XREC_ERR_VOD_CA_INTERNAL_ERROR_2 = 75, /*!< @brief For VOD connection - failure due to internal CA error. */
	E_XREC_ERR_VOD_CA_INTERNAL_ERROR_3 = 76,  /*!< @brief For VOD connection - failure due to internal CA error. */
	E_XREC_ERR_VOD_CA_INTERNAL_ERROR_4 = 77,  /*!< @brief For VOD connection - failure due to internal CA error. */
	E_XREC_ERR_VOD_CA_INTERNAL_ERROR_5 = 78,   /*!< @brief For VOD connection - failure due to internal CA error. */
	E_XREC_ERR_VOD_CA_INTERNAL_ERROR_6 = 79,  /*!< @brief For VOD connection - failure due to internal CA error. */
	E_XREC_ERR_VOD_CA_INTERNAL_ERROR_7 = 80,  /*!< @brief For VOD connection - failure due to internal CA error. */
	E_XREC_ERR_VOD_CA_INTERNAL_ERROR_8 = 81,  /*!< @brief For VOD connection - failure due to internal CA error. */
	E_XREC_ERR_VOD_CA_INTERNAL_ERROR_9 = 82,   /*!< @brief For VOD connection - failure due to internal CA error. */

	E_XREC_ERR_IP_CONTENT_GONE=90, /*!< @brief For IP connection - content has moved to another location */
	E_XREC_ERR_IP_CONTENT_NOT_FOUND=91, /*!< @brief For IP connection - The server has not found anything matching the Request-URI.*/
	E_XREC_ERR_IP_INVALID_URL=92, /*!< @brief For IP connection - invalid URL */
        E_XREC_ERR_IP_OBJECT_REDIRECTED=93, /*!< @brief For IP connection - The response to the request can be found under a different URI */
	E_XREC_ERR_IP_CA_BAD_CARD=94, /*!< @brief For IP connection - signing the NMT114 packets are not correct */
	E_XREC_ERR_IP_CA_CONTENT_ERROR=95, /*!< @brief For IP connection - CA content error */
	E_XREC_ERR_IP_CA_CONTENT_NOT_FOUND=96, /*!< @brief For IP connection - Missing OECMs at PAS */
	E_XREC_ERR_IP_IMPORT_BAD_FILE=97, /*!< @brief For IP connection - Bad NFF file*/
	E_XREC_ERR_IP_ERR_CA_INTERNAL=98, /*!< @brief For IP connection - Internal error*/
	E_XREC_WARN_REASON_THERMAL_SHUTDOWN=99,
	E_XREC_ERR_REASON_CONNECTION_ERROR = 100,		/*!< @brief For IP connection - Error during connection config */

	E_XREC_ERR_IP_HTTP_REQUEST_TIMED_OUT = 101,		/*START - Add during OTT*/
	E_XREC_ERR_IP_HTTP_BAD_REQUEST = 102,
	E_XREC_ERR_IP_HTTP_PROTOCOL_ERR = 103,
	E_XREC_ERR_IP_CONNECT_REQ_FAILED = 104,
	E_XREC_ERR_IP_HTTP_INTERNAL_ERROR =105,
	E_XREC_ERR_IP_SERVER_ERROR = 106,
	E_XREC_ERR_IP_NETWORK_DOWN =107,
	E_XREC_ERR_IP_CONNECTION_REFUSED =108,
	E_XREC_ERR_IP_ACCESS_DENIED =109,
	E_XREC_ERR_IP_DNS_FAILED =110,
	E_XREC_ERR_IP_ERROR_UNSPECIFIED = 111,
	E_XREC_ERR_IP_PROTOCOL_NOT_SUPPORTED =112,
	E_XREC_ERR_ABR_POINTER_FILE_ACQUISITION_FAILED =113,
	E_XREC_ERR_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED =114,
	E_XREC_ERR_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE =115,
	E_XREC_ERR_ABR_META_DATA_IS_NOT_AVAILABLE =116,
	E_XREC_ERR_PMT_IS_NOT_AVAILABLE =117,
	E_XREC_ERR_EVENT_UNDERFLOW =118,						/*END-Add during OTT*/
	E_XREC_ERR_FILE_METADATA_WRONG_EVENT = 119,     /*!< @brief failed because of  metadata in file "nff" has wronge event */
	E_XREC_ERR_FILE_METADATA_WRONG_PACKET = 120,  /*!< @brief failed because of  metadata in file "nff" has wronge packet */
	E_XREC_ERR_FILE_METADATA_WRONG_TIME = 121,  /*!< @brief failed because of  metadata in file "nff" has wronge time */
	E_XREC_ERR_FILE_METADATA_OUT_OF_ORDER = 122,  /*!< @brief failed because of  metadata in file "nff" has out of order packet number (or time) */
	E_XREC_ERR_FILE_METADATA_MISSING_EVENT = 123,  /*!< @brief failed because of  metadata in file "nff" has missing event   */
	E_XREC_ERR_FILE_METADATA_UNEXPECTED_EVENT = 124,  /*!< @brief failed because of  metadata in file "nff" has unexpected event */
	E_XREC_ERR_FILE_METADATA_INVALID_PARAM = 125,  /*!< @brief failed because of invalid value of one of the fields of the NFF file parameter*/
	E_XREC_ERR_REASON_MOVED_TO_PAST = 126,	/*!< @brief Recording Failed when the event was moved beyond the current system time*/
	E_XREC_WARN_REASON_DEVICE_ACTIVITY_STOPPED = 127,/*!< @brief Recording was stopped due removal of externa device in dvrlite */
	E_XREC_ERR_IP_CA_SCRAMBLING_INFO = 128, /*!< @brief For IP connection  - Asset's clear content status from OIG and the ECM info in NFF file are not matching */
	E_XREC_ERR_IP_MAX_SESSION_REACHED = 129,	/*MR-DVR Server reached maximum supported clients*/
	E_XREC_WARN_REASON_TUNER_DEVICE = 130,	/*!< @brief Pluggable DTT tuner not connected (Viasat DTT)*/
	E_XREC_ERROR_UNKNOWN_SERVICE = 131, /*!< brief For DTT service recording booked earlier and box gets rebooted without signal. Core can't return appropriate error code */
    E_XREC_WARN_REASON_UNDERFLOW  =132,
    E_XREC_WARN_REASON_UNDERFLOW_RECOVERED=133,
	E_XREC_ERR_REASON_START_FAILED = 134,		/*!< @brief Start failed from core */
	E_XREC_ERR_REASON_CODEC_CONFIG_FAILED = 135, /*!< @brief Configure failed due to codec configuration failure */
	E_XREC_ERR_REASON_TUNER_CONFIG_FAILED = 136, /*!< @brief Configure failed due to tuner configuration failure */
	E_XREC_ERR_REASON_FILE_SRC_CONFIG_FAILED = 137, /*!< @brief Configure failed due to file source configuration failure */
	E_XREC_ERR_REASON_DEMUX_INIT_FAILED = 138,	/*!< @brief Configure failed due to demux initialization */
	E_XREC_ERR_REASON_XCONN_CONFIG_TIMEDOUT = 139, /*!< @brief No callback for configure request is arrived from core */
	E_XREC_ERR_REASON_XCONN_RUN_TIMEDOUT = 140,		/*!< @brief No callback for run request is arrived from core */
	E_XREC_ERR_REASON_REC_TRIGGER_FAILED_UNKNOWN = 141,	/*!< @brief Unknown scenario where no recording is triggerred even box is alive */
	E_XREC_ERR_REASON_XCONN_RUN_FAILED = 142,	/*!< @brief RUN call to core returned failure  */
	E_XREC_ERR_REASON_NOT_ENOUGH_CONTENT = 143,		/*!< @brief RCM send stop instruction due to some disc conflict */
    E_XREC_ERR_REASON_NO_DECODER=144,	/*@brief Decoder not available*/
    E_XREC_WARN_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE = 145, /*@brief Device activity stopped because of software update */
    E_XREC_WARN_REASON_STOPPED_FOR_SCANNING = 146, /*@brief  Use case is stopped because of scan request */
    E_XREC_WARN_REASON_CARD_REMOVED = 147,	/*@brief  Use case is stopped because of smartcard removal*/
    E_XREC_WARN_REASON_FEATURE_DISABLED = 148, /*@brief  Use case is disabled from headend */
    E_XREC_ERR_REASON_MGW_NOT_RESPONDING=149,	/*@brief Media Gatway Server Not Responding*/
    E_XREC_ERR_REASON_MGW_MAX_CONNECTIONS_REACHED=150,	/*@brief Media Gatway Server Max connections Reached*/
    E_XREC_ERR_REASON_MGW_COMMUNICATION_ERROR =151,	/*@brief Media Gatway Communication Error*/

	E_XREC_WARN_DRM_LICENSE_LOCALISATION_NOT_ALLOWED = 152, /*!< @brief DRM license localisation issue*/
	E_XREC_WARN_DRM_NOT_ENTITLED = 153, /*!< @brief DRM license not valid*/
	E_XREC_WARN_DRM_ENTITLEMENT_EXPIRED = 154, /*!< @brief DRM license expired*/
	E_XREC_WARN_DRM_IDENTITY_RENEWAL_FAILED = 155, /*!< @brief DRM identity renewal was failed*/
	E_XREC_WARN_DRM_SERVER_COMMUNICATION_FAILED = 156, /*!< @brief server not reachable*/
	E_XREC_WARN_DRM_SERVER_COMMUNICATION_TIMEDOUT = 157, /*!< @brief DRM server timeout*/
	E_XREC_WARN_DRM_CA_DESCRAMBLING_NOT_ALLOWED = 158, /*!< @brief CA descrambling is not allowed by DRM*/
	E_XREC_WARN_DRM_DOMAIN_RESTRICTED = 159, /*!< @brief DRM domain is not valid*/
	E_XREC_WARN_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME = 160,   /*!< @brief DRM license invalid encryption*/
	E_XREC_WARN_DRM_SUBLICENSE_MISSING = 161,  /*!< @brief DRM Sub license is missing*/
	E_XREC_WARN_DRM_LICENSE_TEMPLATE_ERROR = 162, /*!< @brief DRM license template issue*/
	E_XREC_WARN_DRM_ACCESS_DENIED = 163, /*!< @brief DRM access is not allowed*/
	E_XREC_WARN_DRM_CONCURRENCY_ERROR = 164, /*!< @brief DRM concurrency error*/
	E_XREC_WARN_DRM_LICENSE_TEMPLATE_MISSING = 165, /*!< @brief DRM license template missing*/
	E_XREC_WARN_DRM_SEC_DEVICE_ERROR = 166,   /*!< @brief DRM swecurity device error*/
       E_XREC_WARN_DRM_LAUNCH_SDLL_FAIL = 167,          /*!< @brief DRM launch SDLL failed*/
       E_XREC_WARN_DRM_MISSING_ACTIVATION_DATA = 168,       /*!< @brief DRM missing activation data*/
       E_XREC_WARN_DRM_NO_DEVICE_ERROR = 169,            /*!< @brief DRM no device*/

    /* ABR VOD DLD rlated error code mapping */
       E_XREC_ERR_REASON_AUTH_TOKEN_FETCH_IP_HTTP_BAD_REQUEST = 170,
       E_XREC_ERR_REASON_AUTH_TOKEN_FETCH_IP_ACCESS_DENIED = 171,
       E_XREC_ERR_REASON_AUTH_TOKEN_FETCH_IP_CONTENT_NOT_FOUND = 172,
       E_XREC_ERR_REASON_AUTH_TOKEN_FETCH_IP_SERVER_ERROR = 173,
       E_XREC_ERR_REASON_AUTH_TOKEN_FETCH_IP_HTTP_REQUEST_TIMED_OUT = 174,
       E_XREC_ERR_REASON_AUTH_TOKEN_FETCH_IP_ERROR_UNSPECIFIED = 175,

       E_XREC_ERR_REASON_PROV_FETCH_IP_HTTP_BAD_REQUEST = 176,
       E_XREC_ERR_REASON_PROV_FETCH_IP_ACCESS_DENIED = 177,
       E_XREC_ERR_REASON_PROV_FETCH_IP_CONTENT_NOT_FOUND = 178,
       E_XREC_ERR_REASON_PROV_FETCH_IP_SERVER_ERROR = 179,
       E_XREC_ERR_REASON_PROV_FETCH_IP_HTTP_REQUEST_TIMED_OUT = 180,
       E_XREC_ERR_REASON_PROV_FETCH_IP_ERROR_UNSPECIFIED = 181,

       E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_TYPE_ERROR = 182,
       E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_NOT_SUPPORTED = 183,
       E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_INVALID_STATE = 184,
       E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_NEED_DEV_CERT = 185,
       E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_SESS_NOT_FOUND = 186,
       E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_NO_KEY = 187,
       E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_RANGE_ERR = 188,
       E_XREC_ERR_REASON_PROV_UPDATE_CDM_ERR_UNEXPECTED_ERR = 189,

       E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_TYPE_ERROR = 190,
       E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_NOT_SUPPORTED = 191,
       E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_INVALID_STATE = 192,
       E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_NEED_DEV_CERT = 193,
       E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_SESS_NOT_FOUND = 194,
       E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_NO_KEY = 195,
       E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_RANGE_ERR = 196,
       E_XREC_ERR_REASON_KEY_UPDATE_CDM_ERR_UNEXPECTED_ERR = 197,

       E_XREC_ERR_REASON_LIC_FETCH_BAD_REQUEST = 198,
       E_XREC_ERR_REASON_LIC_FETCH_INVALID_TOKEN = 199,
       E_XREC_ERR_REASON_LIC_FETCH_EXPIRED_TOKEN = 200,
       E_XREC_ERR_REASON_LIC_FETCH_INVALID_ACTIVATION_CHALLENGE = 201,
       E_XREC_ERR_REASON_LIC_FETCH_INVALID_IDENTITY_TOKEN = 202,
       E_XREC_ERR_REASON_LIC_FETCH_EXPIRED_IDENTITY_TOKEN = 203,
       E_XREC_ERR_REASON_LIC_FETCH_NOT_ENTITLED = 204,
       E_XREC_ERR_REASON_LIC_FETCH_IP_ERROR_UNSPECIFIED = 205,

       E_XREC_ERROR_REASON_KEY_GENERATION_ERROR = 206,
       E_XREC_ERROR_REASON_DECRYPTER_CREATION_ERROR = 207,
       E_XREC_ERR_REASON_MGW_READ_ERROR =208,/*@brief IP Client read error for streaming from Media Gatway */
       E_XREC_WARN_REASON_THIRD_PARTY_SCRAMBLED_SERVICE = 209,
       E_XREC_WARN_REASON_THIRD_PARTY_SCRAMBLED_SERVICE_PMT_CHANGE = 210,
       E_XREC_ERR_LAST                            /*!< @brief Last enum value. */
#ifdef ENABLE_LP64_SUPPORT
    ,E_XREC_ERR_64BIT_LAST = 0xFFFFFFFFFFFFFFFFUL
#endif /* ENABLE_LP64_SUPPORT */

} XRECORD_REASON;

/** @brief Transcoding reason codes*/

typedef enum TRANSCODE_ERROR_REASON_ {

	TRANSCODE_ERR_OK,
	TRANSCODE_ERR_UNKNOWN,
	TRANSCODE_ERR_SOURCE_FAILED,
	TRANSCODE_ERR_SOURCE_NOT_FOUND,
	TRANSCODE_ERR_CONTENT_NOT_AUTHORISED,
	TRANSCODE_ERR_NO_PROGRAM_INFO,
	TRANSCODE_ERR_DRM_LICENSE_LOCALIZATION_ERROR,
	TRANSCODE_ERR_DRM_LICENSE_CONTENT_NOT_ENTITLED,
	TRANSCODE_ERR_DRM_LICENSE_CONTENT_EXPIRED,
	TRANSCODE_ERR_DRM_LICENSE_PLAYBACK_NOT_ALLOWED,
	TRANSCODE_ERR_DRM_LICENSE_TEMPLATE_MISSING,
	TRANSCODE_ERR_DRM_LICENSE_TEMPLATE_INVALID,
	TRANSCODE_ERR_DISK_READ_FAILED,
	TRANSCODE_ERR_DISK_WRITE_FAILED,
	TRANSCODE_ERR_DEVICE_FAILED,
	TRANSCODE_ERR_MW_SHUTDOWN,
    TRANSCODE_ERR_CA_DESCRAMBLING_NOT_ALLOWED,

}TRANSCODE_ERROR_REASON;

/* @} */

/*****************************************************************************/
/* XCATALOG definitions section */
/** @addtogroup x37_catalog_prog_operations  */
/* @{ */

/** @brief catalog program ID */
typedef XULONG      XPROGRAM_ID;

/** @brief ppvman program ID */
typedef XULONG      XPPVMAN_ID;

#define XPROGRAM_ID_ILLEGAL     (0)  /*!< @brief illegal program ID value */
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
/* @} */


/*****************************************************************************/
/* XCLIENT definitions section */
/** @addtogroup x37_client  */
/* @{ */

/** @brief a client ID */
typedef XULONG		XCLIENT_ID;

#define XCLIENT_ILLEGAL_ID	(0xffffffff) /*!< @brief client ID illegal value */

/* @} */

/*****************************************************************************/
/* XQUOTA definitions section */

/** @addtogroup x37_quota  */
/* @{ */

/** @brief disk quota ID,  currently #XQUOTA_ID must be defined between 0 to #XQUOTA_MAX_QUOTAS - 1 */
typedef XULONG	XQUOTA_ID;
/* @} */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



/*****************************************************************************/
/* Deprecated definitions section */
/* The definitions below are kept in this h file for backwards compatibility */

/** @addtogroup x37_catalog_deprecated */
/* @{ */

/* those values have been reused and are defined here only for backwards compatibility to different values */
#define E_XREC_ERR_REASON_RESERVED_3 (1111)
#define E_XREC_ERR_REASON_RESERVED_4 (1112)
/* @} */


#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_COMMON_H_ */

