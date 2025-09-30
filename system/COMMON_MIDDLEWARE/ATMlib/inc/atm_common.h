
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

#ifndef _ATM_COMMON_H
#define _ATM_COMMON_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "system_common.h"
#include "systemlocator.h"
#include "systemtime.h"

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/** @brief The ATM API unique ID */
enum ATM_IF_ID{
	E_ATM_IF_ID_EXT  = 1,
    E_ATM_IF_ID_LAST
};
	
/** @brief The API status defines */
#define ATM_STATUS_OK				 SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATM_IF_ID_EXT, SEVERITY_NONE, 0) 
										/*!< @brief Success status for ATM*/
#define ATM_STATUS_ERROR			 SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATM_IF_ID_EXT, SEVERITY_SEVERE, 1)
										/*!< @brief General error status for ATM*/
#define ATM_STATUS_END_OF_LIST		 SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATM_IF_ID_EXT, SEVERITY_SEVERE, 2)
										/*!< @brief No more result */
#define ATM_STATUS_NOT_FOUND		 SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATM_IF_ID_EXT, SEVERITY_SEVERE, 3)									
										/*!< @brief Record not found */
#define ATM_STATUS_NOT_SUPPORTED	 SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATM_IF_ID_EXT, SEVERITY_SEVERE, 4)
										/*!< @brief The API is not supported */
#define ATM_STATUS_NOT_READY		 SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATM_IF_ID_EXT, SEVERITY_SEVERE, 5)
										/*!< @brief The ATM is not initialized or is not ready yet */
#define ATM_STATUS_INVALID_PARAMS	 SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATM_IF_ID_EXT, SEVERITY_SEVERE, 6)
										/*!< @brief The supplied parameters are invalid */
#define ATM_STATUS_MISSING_DATA		 SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATM_IF_ID_EXT, SEVERITY_SEVERE, 7)
										/*!< @brief The supplied parameters are invalid */									
#define ATM_STATUS_OUT_OF_RESOURCES	 SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATM_IF_ID_EXT, SEVERITY_SEVERE, 8)
										/*!< @brief No more resources left to execute the API/request */										
#define ATM_STATUS_HANDLE_NOT_EXIST	 SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATM_IF_ID_EXT, SEVERITY_SEVERE, 9)
										/*!< @brief The handle related to this API/request does not exist */
#define ATM_STATUS_DISABLED			 SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATM_IF_ID_EXT, SEVERITY_SEVERE, 10)
										/*!< @brief The handle related to this API/request does not exist */
#define ATM_STATUS_NON_PAIRED_CARD	 SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATM_IF_ID_EXT, SEVERITY_SEVERE, 11)
										/*!< @brief Available CA data is of a non-paired card */
#define ATM_STATUS_BUFFER_TOO_SMALL	 SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATM_IF_ID_EXT, SEVERITY_SEVERE, 12)
										/*!< @brief buffer allocated by the client is too small */


/******************************************************************************/									
/** @brief ATM handle */
typedef uint32_t ATM_COMMON_HANDLE;

/******************************************************************************/
/** @brief Invalid value for ATM handle */
#define ATM_COMMON_HANDLE_INVALID	((uint32_t)0xFFFFFFFF)

/******************************************************************************/
/** @brief profile id value (marks final bit offset profile update callback) */
#define ATM_COMMON_INVALID_PROFILE_ID 0xFFFF

/******************************************************************************/
/** @brief Return state of API*/
typedef enum ATM_COMMON_REQUEST_STATE_
{
	E_ATM_COMMON_REQUEST_STATE_UNDEF = 0,
	E_ATM_COMMON_REQUEST_STATE_SUCCESS, /*the request completed successfully*/
	E_ATM_COMMON_REQUEST_STATE_ERROR,   /*general error - TBD: define specific errors*/
	E_ATM_COMMON_REQUEST_STATE_ABORTED, /*an abort request has been sent by the client*/	
	
	E_ATM_COMMON_REQUEST_STATE_LAST 		/*last */	
}ATM_COMMON_REQUEST_STATE;


/******************************************************************************/
/** @brief  */
typedef enum ATM_COMMON_VIEWING_EVENT_TYPE_
{
 E_ATM_COMMON_VIEWING_EVENT_TYPE_NONE,
 E_ATM_COMMON_VIEWING_EVENT_TYPE_START,
 E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP,
 E_ATM_COMMON_VIEWING_EVENT_TYPE_SPEED_CHANGE,
 E_ATM_COMMON_VIEWING_EVENT_TYPE_FAILED,
 E_ATM_COMMON_VIEWING_EVENT_TYPE_EXCEPTION,
 E_ATM_COMMON_VIEWING_EVENT_TYPE_LIVE_CAMPAIGN,
 E_ATM_COMMON_VIEWING_EVENT_TYPE_INACTIVE_NOW_CAPPED,
 E_ATM_COMMON_VIEWING_EVENT_TYPE_LAST
}ATM_COMMON_VIEWING_EVENT_TYPE;

/******************************************************************************/
/** @brief  */
typedef enum ATM_COMMON_REPORT_SESSION_EVENT_TYPE_
{
	E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_NONE,
	E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_START,
	E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_STOP,
	E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_LAST
}ATM_COMMON_REPORT_SESSION_EVENT_TYPE; 

/******************************************************************************/
/** @brief  */
typedef enum ATM_COMMON_REPORT_SESSION_TYPE_
{
	ATM_COMMON_REPORT_SESSION_TYPE_NONE,
	ATM_COMMON_REPORT_SESSION_TYPE_LIVE,
	ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK,
	ATM_COMMON_REPORT_SESSION_TYPE_LAST
}ATM_COMMON_REPORT_SESSION_TYPE; 

/******************************************************************************/
/** @brief  Ad type
*/										
typedef uint32_t ATM_COMMON_AD_TYPE;
#define E_ATM_COMMON_AD_TYPE_NONE     		0x00U
#define E_ATM_COMMON_AD_TYPE_SUBSTITUTION	0x01U
#define E_ATM_COMMON_AD_TYPE_LIVE			0x02U

/******************************************************************************/
/** @brief  session type
 evety session will handle its own clash grups
 shared sessions will use relative evaluations metode as they ware a singel relative session.
*/		
#define ATM_COMMON_CONTEXT_TYPE uint8_t
#define E_ATM_COMMON_CONTEXT_TYPE_INVALID           0x00U
#define E_ATM_COMMON_CONTEXT_TYPE_GLOBAL            0x01U
#define E_ATM_COMMON_CONTEXT_TYPE_LOCAL		        0x02U
#define E_ATM_COMMON_CONTEXT_TYPE_GLOBAL_RECORD     0x03U

/******************************************************************************/
/** @brief  session handle passed from ASM
*/		

typedef uint32_t ATM_COMMON_SESSION_HANDLE;

/******************************************************************************/
/** @brief  session info
*/		
typedef struct ATM_COMMON_CONTEXT_INFO_
{
	ATM_COMMON_CONTEXT_TYPE	context_type;
}ATM_COMMON_CONTEXT_INFO;


/******************************************************************************/
/** @brief  Ad entry (in playlist evaluated by ATM)
*/				
typedef struct ATM_COMMON_AD_ENTRY_DATA_
{
	uint32_t  				campaign_id; 	
	uint32_t				ad_id; 			
	uint32_t				ad_instance_id; 
	uint32_t				duration;
	SYSTEMLOCATOR_Handle	syslocator_handle;
	ATM_COMMON_AD_TYPE		ad_type;
	xint64_t				out_pts;
	xint64_t				in_pts;
}ATM_COMMON_AD_ENTRY_DATA;

/******************************************************************************/
/** @brief 
*/		

/** @brief  */
typedef enum ATM_COMMON_ASSET_TYPE_
{
	ATM_COMMON_ASSET_TYPE_NONE,
	ATM_COMMON_ASSET_TYPE_SA,
	ATM_COMMON_ASSET_TYPE_MAIN,
	ATM_COMMON_ASSET_TYPE_LAST
}ATM_COMMON_ASSET_TYPE; 


typedef struct ATM_COMMON_AD_INFO_
{
	uint32_t     campaign_id;  
	uint32_t     ad_id;    
	uint32_t     ad_instance_id; 
	uint32_t     avail_id;
	uint32_t     source_locator; 
}ATM_COMMON_AD_INFO;

/******************************************************************************/
/** @brief 
*/	
typedef struct ATM_COMMON_AD_PLAYBACK_INFO_
{ 
	int32_t				speed;			/* Speed of playback */  
	xint64_t			offset;			/* Position in ms in the SA */
	SYSTEMTIME_TIMEDATE	time_sec;		/* SYSTEM time of the SA in seconds */
	uint32_t			time_milli;		/* The remainder in milliseconds */
}ATM_COMMON_AD_PLAYBACK_INFO;

/******************************************************************************/
/** @brief Client callback function called when ATM completes evaluating data by rules. 
	       Callback will be called in any case, even if a request for abort has been sent by the client. In this case request_state =  ATM_STATUS_OPERATION_ABORTED
	       Parameters:
		   playlist_handle		handle of playlist
		   ad_array			pointer to array, which was allocated by client and populated by ATM
		   array_size		size of ad_array (max size is defined by client in max_array_size, ATM_API_EvaluateRulesData)
		   request_state		state of the request, can be one of ATM_COMMON_REQUEST_STATE
      @see ATM_API_EvaluateRulesData(), ATM_API_AbortRulesDataEvaluation()
*/
typedef void (*ATM_COMMON_EVAL_RULES_CALLBACK)(ATM_COMMON_HANDLE playlist_handle,
											   ATM_COMMON_AD_ENTRY_DATA * ad_array,
										       uint16_t array_size,
										       ATM_COMMON_REQUEST_STATE request_state);


/******************************************************************************/
/******************************************************************************/
/* Profile-based addressing of TMS messages Interface */
/******************************************************************************/
/** @brief ATM's Profile Update handle */
typedef uint32_t ATM_PROFILE_UPDATE_HANDLE;


/** @brief  */
typedef enum ATM_PROFILE_EXPRESSION_UPDATE_MODE_
{
	ATM_PROFILE_EXPRESSION_UPDATE_MODE_NONE,
	ATM_PROFILE_EXPRESSION_UPDATE_MODE_TRUE,
	ATM_PROFILE_EXPRESSION_UPDATE_MODE_FALSE,
	ATM_PROFILE_EXPRESSION_UPDATE_MODE_ALL,
	ATM_PROFILE_EXPRESSION_UPDATE_MODE_LAST
}ATM_PROFILE_EXPRESSION_UPDATE_MODE; 


/******************************************************************************/
/** @brief Client callback function called after profile is updated, for every profile ID that matches the update mode policy
	       Parameters:
		   profile_id			Profile ID number
		   expression_value		Expression value (true/false) for above profile ID number
		   bit_offset_value		Bit offset value (0-53) for above profile ID number(0xFF for invalid if enabled)
		   last_update_mark		Set to true only for last call relevant for current profile update
      @see ATM_API_RegisterProfileUpdateCallback(), ATM_API_UnregisterProfileUpdateCallback()
*/
typedef void (*ATM_PROFILE_UPDATE_CALLBACK)(uint16_t	profile_id,		
											bool		expression_value,
											uint8_t		bit_offset_value,
											bool		last_update_mark,
											void		*pCookie);


/******************************************************************************/

/*temporary commented until API's using these types will be implemented*/
#if 0
/*Yonit: TBD, change these defines*/
typedef struct _ATMLIB_AD_PLAYBACK_PAYLOAD
{ 
	uint32_t  	nCampaignID;	
	uint32_t	nAdID;
	uint8_t		pExternalAdID[ATMLIB_MAX_INDUSTRY_IDENTIFIER_LENGTH];
	uint32_t	nExternalAdIDLength;
	uint32_t	nAdInstanceID;
	int32_t		nSpeed;                 /* speed of playback           */  
	uint32_t	nOffset;                /* offset in ms in the ad file */
}ATMLIB_AD_PLAYBACK_PAYLOAD;

#define E_ATMLIB_AD_TYPE_SUBSTITUTION  (0x01)
#define E_ATMLIB_AD_TYPE_LIVE		   (0x02)
typedef uint32_t ATMLIB_AD_TYPE;
typedef struct _ATMLIB_AD_IMPRESSION_DATA
{
	uint32_t  	nCampaignID;
	uint32_t	nAdID;
	uint8_t		pExternalAdID[ATMLIB_MAX_INDUSTRY_IDENTIFIER_LENGTH];
	uint32_t	nExternalAdIDLength;
}ATMLIB_AD_IMPRESSION_DATA;

typedef enum _ATMLIB_EVENT_TYPE
{
	E_ATMLIB_EVENT_TYPE_NONE,

	E_ATMLIB_EVENT_TYPE_OPENED,
	E_ATMLIB_EVENT_TYPE_CLOSED,
	E_ATMLIB_EVENT_TYPE_SPEED_CHANGED,

	E_ATMLIB_EVENT_TYPE_LAST
}ATMLIB_EVENT_TYPE;

typedef void (*ATMLIB_AD_IMPRESSION_CALLBACK)(ATMLIB_AD_IMPRESSION_DATA *data);

#define ATMLIB_MAX_INDUSTRY_IDENTIFIER_LENGTH (256)

#define ATMLIB_MAX_LOCATOR_SIZE               (256) /**<	@brief Max locator length */

#endif

/*****************************************************************************/

#endif      /* _ATM_COMMON_H */

