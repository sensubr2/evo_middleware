/*===========================================================================*/
/** @mainpage  meta_sup.h -- XTV Services (Metadata) support include file
 *
 * This file contains definitions for access to various support functions used
 * within the XTV Services (Metadata) component.
 *
 * Copyright (C) 2002 NDS.  All rights reserved.
 *
 * @author Eric Goldstein
 *
 * @date 15-06-04
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/
#ifndef _INC_META_SUP
#define _INC_META_SUP

#include "meta_def.h"
#include "meta_srv.h"
#include "meta_rpl.h"
#include "meta_var.h"
#include "meta_mst.h"

/******************** TYPE DEFINITIONS ****************************************/

/** @defgroup enums Enumerations
 *
 * @{
 */

/** @brief Define the events that can be sent to a Conversion Handler.
 */
typedef enum _CONVERT_HANDLER_EVENT
{
	CONVERT_HANDLER_START,   /*<! @brief */
	CONVERT_HANDLER_STOP	 /*<! @brief */
} CONVERT_HANDLER_EVENT;

/** @} 
    * End of group belonging
    */

/*===========================================================================*/
/** @brief todo {ASYNC}
 *	  
 *     
 *
 *	  @param[in] contextHandle				A handle for a metadata context
 *    @param[in] connectionHandle						
 *    @param[in] src_url
 *     
 */
/*===========================================================================*/
typedef META_STATUS (*META_FN_OPEN_REC_NOTIFY)	(META_CONTEXT		masterConHandle,
												 XCONNECTION		connectionHandle,
												 META_FILE_DIR		src_url);

/*===========================================================================*/
/** @brief todo {ASYNC}	  
 *     
 *	  @param[in] contextHandle				A handle for a metadata context
 *     
 */
/*===========================================================================*/
typedef META_STATUS (*META_FN_PREPARE_NOTIFY)	(META_CONTEXT			contextHandle,
												 META_PREPARE_ACTIVITY	prepareActivity);

/*===========================================================================*/
/** @brief todo {ASYNC}	  
 *     
 *	  @param[in] contextHandle				A handle for a metadata context
 *     
 */
/*===========================================================================*/
typedef META_STATUS (*META_FN_RUN_NOTIFY)	(META_CONTEXT		contextHandle);


/*===========================================================================*/
/** @brief todo {ASYNC}	  
 *     
 *	  @param[in] contextHandle				A handle for a metadata context
 *     
 */
/*===========================================================================*/
typedef META_STATUS (*META_FN_RUNNING_NOTIFY)	(META_CONTEXT		contextHandle);


typedef META_STATUS (*META_FN_OPEN_PLAY_NOTIFY)	(META_CONTEXT		playConHandle,
												 XCONNECTION		connectionHandle,
												 META_FILE_DIR		src_url,
												 const char		   *dest_url);

/*===========================================================================*/
/** @brief todo {ASYNC}	  
 *     
 *	  @param[in] contextHandle				A handle for a metadata context
 *     
 */
/*===========================================================================*/
typedef META_STATUS (*META_FN_STOP_NOTIFY)	(META_CONTEXT			contextHandle);

/*===========================================================================*/
/** @brief todo {ASYNC}	  
 *     
 *	  @param[in] contextHandle				A handle for a metadata context
 *     
 */
/*===========================================================================*/
typedef META_STATUS (*META_FN_FREE_NOTIFY)	(META_CONTEXT			contextHandle);

/*===========================================================================*/
/** @brief todo {ASYNC}	  
 *     
 *	  @param[in] contextHandle				A handle for a metadata context
 *     
 */
/*===========================================================================*/
typedef META_STATUS (*META_FN_CLOSE_NOTIFY)	(META_CONTEXT			contextHandle);

/*===========================================================================*/
/** @brief todo {ASYNC}
 *	  
 * this callback is called from meta_sup to meta_srp to report on a state
 *     
 *	  @param[in] contextHandle				A handle for a metadata context
 *	  @param[in] state				
 *	  @param[in] activity	
 *	  @param[in] status				
 *	  @param[in] errorType				
 *	  @param[in] packetNumber				
 *	  @param[in] packetTime				
 *     
 */
/*===========================================================================*/
typedef void (*META_FN_STATE_NOTIFY)	(META_CONTEXT			contextHandle,
										 XCONNECTION			connectionHandle,
										 META_CONTEXT_STATE		state,
										 META_PREPARE_ACTIVITY	activity,
										 META_STATUS			status,
										 META_ERROR_TYPE		errorType,
										 META_PACKET_NUM		packetNumber,
										 META_TIME				packetTime);

/*===========================================================================*/
/** @brief todo {ASYNC}
 *	  
 *     
 *
 *	  @param[in] masterConHandle
 *    @param[in] convertEvent
 *
 *     
 */
/*===========================================================================*/
typedef void (*META_FN_CONVERT_HANDLER)	(META_CONTEXT			masterConHandle,
										 CONVERT_HANDLER_EVENT	convertEvent);

/*===========================================================================*/
/** @brief todo {ASYNC}
 *	  
 *      
 *
 *	  @param[in]  playConHandle
 *    @param[out] pMinJump		todo	{SIZEPARAM() SIZECONST(UNDEFINED)}
 *
 *      
 */
/*===========================================================================*/
typedef META_STATUS (*META_FN_MIN_JUMP_HANDLER)	(META_CONTEXT		playConHandle,
												 META_TIME		   *pMinJump);

/*===========================================================================*/
/** @brief  todo {ASYNC}
 *
 *	  @param[in] playConHandle
 *    @param[in] mode
 *
 *      
 */
/*===========================================================================*/
typedef void (*META_FN_PL_RANGE_MODE_NOTIFY)	(META_CONTEXT				playConHandle,
												META_PLAYBACK_RANGE_MODE	mode);

/*===========================================================================*/
/** @brief todo {ASYNC}
 *
 *	  @param[in] playConHandle
 *    @param[in] startPacketNumber
 *    @param[in] rangeLength
 *      
 */
/*===========================================================================*/
typedef void (*META_FN_PL_ADVISE_RANGE_NOTIFY)	(META_CONTEXT			playConHandle,
												 META_PACKET_NUM		startPacketNumber,
												 META_PACKET_NUM		rangeLength);

/*===========================================================================*/
/** @brief todo {ASYNC}
 *
 *	  @param[in]  	playConHandle
 *    @param[in] 	refPacketNum
 *    @param[out]   pPolarity			  
 *    @param[out]   pKeyPeriodStart		   	
 *    @param[out]   pKeyPeriodEnd
 *
 */
/*===========================================================================*/
typedef META_STATUS (*META_FN_POL_BY_PACKET_NUM)		(META_CONTEXT			playConHandle,
														 META_PACKET_NUM		refPacketNum,
														 int			       *pPolarity,
														 META_PACKET_NUM	   *pKeyPeriodStart,
														 META_PACKET_NUM	   *pKeyPeriodEnd);

/*===========================================================================*/
/** @brief  todo {ASYNC}
 *	  
 *
 *	  @param[in] 	playConHandle
 *    @param[in] 	startPacketNumber
 *    @param[in]	rangeLength
 *
 *      
 */
/*===========================================================================*/
typedef void (*META_FN_PL_RANGE_NOTIFY)	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		startPacketNumber,
										 META_PACKET_NUM		rangeLength);

/*===========================================================================*/
/** @brief todo {ASYNC}
 *	  
 *
 *	  @param[in] playConHandle
 *    @param[in] playbackSpeed
 *
 *      
 */
/*===========================================================================*/
typedef void (*META_FN_PL_SPEED_NOTIFY)	(META_CONTEXT			playConHandle,
										 int					playbackSpeed);

/*===========================================================================*/
/** @brief todo {ASYNC} 
 *	  
 *       
 *
 *	  @param[in] playConHandle
 *    @param[in] packetNumber
 *
 *       
 */
/*===========================================================================*/
typedef void (*META_FN_PL_POS_NOTIFY)	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		packetNumber);

/*===========================================================================*/
/** @brief todo {ASYNC}
 *	  
 * 
 *	  @param[in] masterConHandle
 *    @param[in] packetNumber
 *
 *        
 */
/*===========================================================================*/
typedef void (*META_FN_RC_CUT_NOTIFY)	(META_CONTEXT			masterConHandle,
										 META_PACKET_NUM		packetNumber);

/*===========================================================================*/
/** @brief todo {ASYNC}
*	  
* 
*	 @param[in] session_handle
*    @param[in] client_id
*
*        
*/
/*===========================================================================*/
typedef void (*META_FN_GENERAL_NOTIFY)(XULONG     cookie);
 


/*===========================================================================*/
/** @brief notify client about shrec trunction
 *	  
 * 
 *	  @param[in] masterConHandle
 *    @param[in] truncatePacket
 *
 *        
 */
/*===========================================================================*/
typedef void (*META_FN_TRUNCATE_NOTIFY)	(META_CONTEXT			masterConHandle,
										 	 META_PACKET_NUM		truncatePacket);


/*===========================================================================*/
/** @brief notify client about shrec garbage collection
 *	  
 * 
 *	  @param[in] masterConHandle
 *    @param[in] packetNumber
 *
 *        
 */
/*===========================================================================*/
typedef void (*META_FN_GC_NOTIFY)	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		startPacket,
									 META_PACKET_NUM		endPacket);


/*===========================================================================*/
/** @brief notify client about shrec deletion
 *	  
 * 
 *	  @param[in] masterConHandle
 *    @param[in] packetNumber
 *
 *        
 */
/*===========================================================================*/
typedef void (*META_FN_DELETE_FILES_NOTIFY)	(META_FILE_DIR    		directoryHandle);




/** @defgroup structs Structs
 *
 * @{
 */

typedef struct _META_REC_STATE_NOTIFY_FUNCS
{
	META_FN_OPEN_REC_NOTIFY		fnOpenRecordNotify;
	META_FN_PREPARE_NOTIFY		fnPrepareRecordNotify;
	META_FN_RUN_NOTIFY			fnRunRecordNotify;
	META_FN_STOP_NOTIFY			fnStopNotify;
	META_FN_FREE_NOTIFY			fnFreeNotify;
	META_FN_CLOSE_NOTIFY		fnCloseNotify;
	XBOOL						bWaitForCallback;
} META_REC_STATE_NOTIFY_FUNCS;

typedef struct _META_REC_RUNNING_NOTIFY_FUNCS
{
	META_FN_RUNNING_NOTIFY		fnRecordRunningNotify;
} META_REC_RUNNING_NOTIFY_FUNCS;

typedef struct _META_PLAY_STATE_NOTIFY_FUNCS
{
	META_FN_OPEN_PLAY_NOTIFY	fnOpenPlayNotify;
	META_FN_PREPARE_NOTIFY		fnPreparePlayNotify;
	META_FN_RUN_NOTIFY			fnRunPlayNotify;
	META_FN_STOP_NOTIFY				fnStopNotify;
	META_FN_FREE_NOTIFY				fnFreeNotify;
	META_FN_CLOSE_NOTIFY			fnCloseNotify;
	XBOOL						bWaitForCallback;
} META_PLAY_STATE_NOTIFY_FUNCS;

typedef struct _META_PLAY_NOTIFY_FUNCS
{
	META_FN_PL_RANGE_MODE_NOTIFY	fnPlayRangeModeNotify;		/*<! @brief */
	META_FN_PL_ADVISE_RANGE_NOTIFY	fnPlayAdviseRangeNotify;	/*<! @brief */
	META_FN_PL_RANGE_NOTIFY			fnPlayRangeNotify;			/*<! @brief */
	META_FN_PL_SPEED_NOTIFY			fnPlaySpeedNotify;			/*<! @brief */
	META_FN_PL_POS_NOTIFY			fnPlayPositionNotify;		/*<! @brief */
} META_PLAY_NOTIFY_FUNCS;

typedef struct _META_RECORD_NOTIFY_FUNCS
{
	META_FN_RC_CUT_NOTIFY		fnCutNotify;/*<! @brief */
} META_RECORD_NOTIFY_FUNCS;

 
/** @} 
    * End of group belonging
    */

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/**
 * @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief Module initialization
 *
 *   This function is called, as part of XTV Services (Metadata) startup, to
 *   initialize these Services.  This involves any required initialization of
 *   static data within this module.
 *
 *   @param[in] pStbStdRecordParams		standard params to pass on start of Record
 *
 *   @param[in] pStbStdPDLParams		standard params to pass on start of Record for PDL only
 *
 *   @param[in] pStbStdPlayParams		standard params to pass on start of Play
 *
 *   @param[in] pStbStdClearPlayParams	standard params to pass on start of clear Play (substitution)
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupportInit	(const STB_RECORD_PARAMS			   *pStbStdRecordParams,
							 const STB_RECORD_PARAMS               *pStbStdPDLParams,
							 const STB_PLAY_PARAMS				   *pStbStdPlayParams,
							 const STB_PLAY_PARAMS				   *pStbStdClearPlayParams);

/*===========================================================================*/
/** @brief  release resources at shut down
 *
 *
 *   @return META_SUCCESS 
 *
 */
/*===========================================================================*/
META_STATUS MetaSupportShutdown(void);

/*===========================================================================*/
/** @brief Module initialization
 *
 *   This function initializes the module.  This is called after memory allocation has finished.
 *   Requesting the memory and initializing it.
 *
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupportSecondInit (void);

/*===========================================================================*/
/** @brief Register Application notification functions
 *
 *   This function is called at initialization time, to save pointers to
 *   applications' notification functions.  These functions are called when a
 *   Context is opened or closed for Recording.
 *
 *   Up to MAX_OPEN_CLOSE_NOTIFY functions may be registered for open
 *   notification, and the same number for close notification.
 *
 *   @param[in] pRecordNotifyFuncs		notification function for open/prepare/            
 *									    run/stop/free/close.  NULL if not required.
 *										Also contains parameter whether or not
 *										to wait for callback.
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaRegAppRecordNotify	(META_REC_STATE_NOTIFY_FUNCS		*pRecordNotifyFuncs)
;

/*===========================================================================*/
/** @brief Register Application notification functions
 *
 *   This function is called at initialization time, to save pointers to
 *   applications' notification functions.  These functions are called when 
 *   Context Recording is Running
 *
 *   Up to MAX_OPEN_CLOSE_NOTIFY functions may be registered for notification.
 *
 *   @param[in] pRecordRunningNotifyFunc	notification function for record
 *											running
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaRegAppRecordRunningNotify	(META_REC_RUNNING_NOTIFY_FUNCS	*pRecordRunningNotifyFunc);

/*===========================================================================*/
/** @brief Register Application notification functions
 *
 *   This function is called at initialization time, to save pointers to
 *   applications' notification functions.  These functions are called when a
 *   Context is opened or closed for playback.
 *
 *   Up to MAX_OPEN_CLOSE_NOTIFY functions may be registered for open
 *   notification, and the same number for close notification.
 *
 *   @param[in] pPlayNotifyFuncs		notification function for open/prepare/            
 *									    run/stop/free/close.  NULL if not required.
 *										Also contains parameter whether or not
 *										to wait for callback.
 *
 * @return	META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaRegAppPlayNotify	(META_PLAY_STATE_NOTIFY_FUNCS		*pPlayNotifyFuncs);

#if	(!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
/** @brief Register Conversion Handler
 *
 *   This function is called at initialization time, to save a pointer to the
 *   function that handles Metadata Conversions.  This function is called when
 *   a Conversion Event must be handled.
 *
 *   Only one META_FN_CONVERT_HANDLER function may be registered, for PECM
 *   Conversion.  If other types of Conversions are defined in the future, the
 *   code will have to be changed to support this.
 *
 *   @param[in] fnConvertHandler		Conversion Handler function
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaRegConvertHandler	(META_FN_CONVERT_HANDLER	fnConvertHandler);

#endif

#if (!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
/** @brief Register min jump Handler
 *
 *   This function is called at initialization time, to save a pointer to the
 *   function that calculates min jump for advise mode.  This function is called when
 *   the play driver queries min jump for very fast trick modes.
 *
 *   Only one META_FN_MIN_JUMP_HANDLER function may be registered.
 *
 *   @param[in] fnMinJumpHandler		Min Jump Handler function
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaRegMinJumpHandler	(META_FN_MIN_JUMP_HANDLER	fnMinJumpHandler);

#endif

#ifdef HR20
/*===========================================================================*/
/** @brief Get polarilty by packet number
 *
 *   This function is called to acquire the scrambling polarity of the main video
 *   PID at the specified packet number. It calls registered get polarity by packet
 *   number function to retreive the information.  This function also returns the
 *   key period start and end packet number.
 *
 *   @param[in]  playConHandle		Handle of the Playing Context
 * 
 *   @param[in]  refPacketNumber	packet number to query
 *
 *   @param[out] pPolarity			polarity at refPacketNum position
 *
 *   @param[out] pKeyPeriodStart	packet number at the star of the key period
 *
 *   @param[out] pKeyPeriodEnd		packet number at the end of the key period
 *
 *   @return META_SUCCESS if successful,
 *
 */
/*===========================================================================*/
META_STATUS MetaSupGetPolByPacketNum	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM	    refPacketNumber,
										 int				   *pPolarity,
										 META_PACKET_NUM	   *pKeyPeriodStart,
										 META_PACKET_NUM	   *pKeyPeriodEnd);
#endif

#if	(!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
/** @brief Register get polarity by packet number Handler
 *
 *   This function is called at initialization time, to save a pointer to the
 *   function that retreives the polarity for certain packet number.
 *
 *   Only one META_FN_POL_BY_PACKET_NUM function may be registered.
 * 
 *   @param[in] fnPolByPacketNumHandler		polarity by packet number Handler function
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaRegGetPolByPacketNumHandler	(META_FN_POL_BY_PACKET_NUM	fnPolByPacketNumHandler);

#endif
#if (!defined META_BUILD_HN_CLIENT) && (defined META_BUILD_LEGACY)
/*===========================================================================*/
/** @brief Register Playback notification functions
 *
 *   This function is called at initialization time, to save a pointer to a
 *   structure of callback functions.  These functions are called when certain
 *   events occur during Playback.
 *
 *   Up to MAX_PLAY_NOTIFY functions may be registered for notification.
 * 
 *   @param[in] pPlayNotifyFuncs	-> structure of notification functions
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaRegPlayNotify	(META_PLAY_NOTIFY_FUNCS	   *pPlayNotifyFuncs);

#endif

#if	(!defined META_BUILD_HN_CLIENT) && (defined META_BUILD_LEGACY)
/*===========================================================================*/
/** @brief Register Recording notification functions
 *
 *   This function is called at initialization time, to save a pointer to a
 *   structure of callback functions.  These functions are called when certain
 *   events occur during Recording.
 *
 *   Up to MAX_RECORD_NOTIFY functions may be registered for notification.
 * 
 *   @param[in] pRecordNotifyFuncs	-> structure of notification functions
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaRegRecordNotify	(META_RECORD_NOTIFY_FUNCS   *pRecordNotifyFuncs);

#endif

/*===========================================================================*/
/** @brief Register close mfs low session notification functions
*
*   This function is called at the release of the mfs low sessoin.
*
*   @param[in] fnCloseSessionNotify	->	the callback function
*   @param[in] sessionHandle		->	the session handle that will be passed to 
*										callback function.
*
*   @return META_SUCCESS if successful, failure status otherwise
*
*/
/*===========================================================================*/
META_STATUS MetaSupAsyncGeneral (	
	META_FN_GENERAL_NOTIFY		fnGeneralNotify,
	XULONG						cookie);


#ifdef META_BUILD_LEGACY
/*===========================================================================*/
/** @brief Register termination notification function
 *
 *   This function is called when a termination should be performed, to save 
 *   pointers to termination notification function.  This function is called 
 *   when no context is active.
 * 
 *   @param[in] fnTermNotify		function to be called when the MDI has shut down
 * 
 *   @param[in] pNotifyData			data that will be returned to the caller of this
 *										function when fnTermNotify is called.{HANDLE}
 *
 *   @return META_ASYNCHRONOUS if successful, META_IN_USE it there is already a termination request is 
 *					     pending, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupRegTermNotify	(META_FN_TERM_NOTIFY	fnTermNotify,
									 void				   *pNotifyData);

#endif

/*===========================================================================*/
/** @brief Register truncation notification function
 *
 *   This function is called when a truncation should be performed
 * 
 *   @param[in] fnTruncateNotify		function to be called when the MDI performed shrec truncation
 * 
 *
 *   @return META_SUCCESS if successful, META_FAIL_TOOMANY_NOTIFY_REG it there is already 
 *
 */
/*===========================================================================*/
META_STATUS MetaRegTruncateNotify(META_FN_TRUNCATE_NOTIFY 	fnTruncateNotify);


/*===========================================================================*/
/** @brief Register truncation notification function
 *
 *   This function is called when GC should be performed
 * 
 *   @param[in] fnGcNotify		function to be called when the MDI performed GC for shrec
 * 
 *
 *   @return META_SUCCESS if successful, META_FAIL_TOOMANY_NOTIFY_REG it there is already 
 *
 */
/*===========================================================================*/
META_STATUS MetaRegGCNotify(META_FN_GC_NOTIFY	fnGcNotify);



/*===========================================================================*/
/** @brief Register truncation notification function
 *
 *   This function is called when a truncation should be performed
 * 
 *   @param[in] fnDeleteFilesNotify		function to be called when the MDI performed shrec deletion
 * 
 *
 *   @return META_SUCCESS if successful, META_FAIL_TOOMANY_NOTIFY_REG it there is already 
 *
 */
/*===========================================================================*/
META_STATUS MetaRegDeleteFilesNotify(META_FN_DELETE_FILES_NOTIFY	fnDeleteFilesNotify);

/*===========================================================================*/
/** @brief Perform Record Open services
 *
 *   This function is called from module meta_prp, when a recording is started.
 *   In response, it
 *   The Start/Stop semaphore is acquired at the start of this process, and
 *   released only at the end.
 *
 *   @param[in] pConnectionHandle			Xconnection for the Recording,or NULL for a data-only Recording
 *   
 *   @param[in]  directoryHandle			platform-specific handle for opening files
 *
 *   @param[in]  appendOffset				number of packets in existing program to be appended to, or 0 if a new program
 *											Note that for GC, this should be INVALID and NOT 0
 *
 *   @param[in]  fnRecordStartNotify		notification function for record start
 *
 *   @param[in]  fnRecordStopNotify			notification function for record stop
 *
 *   @param[in]  fnErrorNotify				error notification function for this Context
 *
 *   @param[in]  fnRecordStateNotify		notification function for states
 *
 *   @param[in]  actionType				    action type for this Context   
 *
 *   @param[out] pMasterConHandle			if META_SUCCESS, set to new Master Context Handle {HANDLE}
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupOpenRecord	(XCONNECTION				   *pConnectionHandle,
								 META_FILE_DIR					directoryHandle,
								 META_PACKET_NUM				appendOffset,
								 META_FN_RECORD_START_NOTIFY    fnRecordStartNotify,
								 META_FN_RECORD_STOP_NOTIFY		fnRecordStopNotify,
								 META_FN_ERROR_NOTIFY			fnErrorNotify,
								 META_FN_STATE_NOTIFY			fnRecordStateNotify,
								 META_ACTION_TYPE				actionType,
								 META_CONTEXT				   *pMasterConHandle);

/*===========================================================================*/
/** @brief Perform GC Open services
 *
 *   This function is called from module meta_prp, when a garbage collection   
 *   session is started.  It in turn calls MetaSupOpenRecord for
 *   META_ACTION_TYPE_GC.                                                  
 *
 *   @param[in]  directoryHandle			platform-specific handle for 
 *											opening files
 *
 *   @param[in]  bPfrGc						Indicates if the GC is called again 
 *											as a result of PFR
 *
 *   @param[out] pMasterConHandle			if META_SUCCESS, set to new Master 
 *											Context Handle.  If there is an
 *											active recording, this is the handle
 *											of that recording, otherwise a new
 *											append is opened and this is its
 *											handle.
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupOpenGcSession(META_FILE_DIR					directoryHandle,
								 XBOOL							bPfrGc,
								 META_CONTEXT				   *pMasterConHandle);

/*===========================================================================*/
/** @brief Perform Record Open services
 *
 *   This function is called from module meta_prp, when a garbage collection   
 *   session is ended.  It in turn calls MetaSupCloseRecord.                                                  
 *
 *   @param[in]  masterConHandle			The context whose GC session is
 *											to be closed.
 *
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupCloseGcSession(META_CONTEXT				   masterConHandle);

/*===========================================================================*/
/** @brief Perform Record Open services
 *
 *   This function is called from module meta_prp, to perform garbage collection.  
 *
 *   @param[in]  masterConHandle			The context on which to do GC 
 *
 *   @param[in]  gcStartByte					The first byte of the GC hole 
 *
 *   @param[in]  gcLength					The length in bytes of the GC hole 
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupGc(	META_CONTEXT				masterConHandle,
							XI64						gcStartByte,
							XI64						gcLength);

/*===========================================================================*/
/** @brief Perform Record Prepare services
 *
 *   This function is called from module meta_prp, when a recording is 
 *   prepared.
 *	 For activity META_PREPARE_ACTIVITY_OPEN_INDEX_FILES, the function is   
 *	 synchronous and will not provide a callback to meta_prp.
 *   For META_PREPARE_ACTIVITY_OPEN_CONFIGURE_RASP, this function is
 *	 asynchronous and will provide a callback to meta_prp to notify that 
 *	 it is done.
 *
 *   @param[in] masterConHandle		Master Context Handle {HANDLE}
 *   @param[in] prepareActivity		The activity for which prepare is being called
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupPrepareRecord	(META_CONTEXT				masterConHandle,
									 META_PREPARE_ACTIVITY		prepareActivity);

/*===========================================================================*/
/** @brief Perform Record Run services
 *
 *   This function is called from module meta_prp, when a recording is run.
 *
 *   @param[in] masterConHandle		Master Context Handle {HANDLE}
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupRunRecord	(META_CONTEXT			   masterConHandle);

/*===========================================================================*/
/** @brief Perform Record Running services
 *
 *   This function is called from module meta_rsp, when first recorded packet
 *	 is received.
 *
 *   @param[in] masterConHandle		Master Context Handle {HANDLE}
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupRecordIsRunning	(META_CONTEXT		masterConHandle);

/*===========================================================================*/
/** @brief Perform Playback Open services
 *
 *   This function is called from module meta_prp, when a playback is started.
 *   In response, it
 *	  1)	calls the Metadata Manager to start playing Metadata;
 *	  2)	attaches to the Context for Playback;
 *	  3)	calls all registered Open Notification Functions.
 *   The Start/Stop semaphore is acquired at the start of this process, and
 *   released only at the end.
 *
 *   @param[in]  pConnectionHandle		-> Xconnection for the Playback,
 *											or NULL for a data-only Playback
 *   
 *   @param[in]  src_url				source of data
 *
 *   @param[in]  dest_url				destination (use) for the data
 *
 *   @param[in]  fnErrorNotify			error notification function for this Context
 *
 *   @param[in]  fnRangeNotify			range notification function for this Context
 *
 *   @param[in]  actionType				action type (normal playback / clear / convert)
 *
 *   @param[in]  fnPlayStateNotify		notification function for states
 *
 *   @param[out] pPlayConHandle		if META_SUCCESS, set to new Play Context Handle
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupOpenPlayback	(XCONNECTION			   *pConnectionHandle,
								 META_FILE_DIR				src_url,
								 const char				   *dest_url,
								 META_FN_ERROR_NOTIFY		fnErrorNotify,
								 META_FN_RANGE_NOTIFY		fnRangeNotify,
								 META_ACTION_TYPE			actionType,
								 META_FN_STATE_NOTIFY		fnPlayStateNotify,
								 META_FN_PLAY_STOP_NOTIFY	fnPlayStopNotify,
								 META_CONTEXT			   *pPlayConHandle);

/*===========================================================================*/
/** @brief Perform Playback Prepare services
 *
 *   This function is called from module meta_prp, when a playback is prepared.
 *
 *   @param[in] playConHandle		Play Context Handle {HANDLE}
 *   @param[in] prepareActivity		The activity for which prepare is being called
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupPreparePlayback	(META_CONTEXT				playConHandle,
									 META_PREPARE_ACTIVITY		prepareActivity);

/*===========================================================================*/
/** @brief Perform Playback Run services
 *
 *   This function is called from module meta_prp, when a playback is run.
 *
 *   @param[in] playConHandle		Play Context Handle {HANDLE}
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupRunPlayback	(META_CONTEXT			   playConHandle);

/*===========================================================================*/
/** @brief  Truncate MDI files for an existing recording
 *
 * This function is called to truncate MDI information at a given offset.
 *
 * @param[in] masterConHandle   Context handle of the recording    
 *
 * @param[in] truncateOffset	packet at which to truncate the data. The MDI
 *								information	past that packet will no longer be
 *								used or provided during subsequent usage of
 *								the recording.
 *
 * @param[out] pDuration     The time of the last safe MDI index (in
 *							 milliseconds from the beginning of the recording)
 *
 * @return	META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupTruncateByPacket	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		lastPacket,
									 META_TIME				*pLastTime);

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
/** @brief Divide a Recording
 *
 *   This function Divides the Metadata files when a Recording is split in two,
 *   with the beginning saved as a new recording (Chopped and Saved).  The
 *   function returns a Handle for the new Context, after attaching to the Context
 *   for Recording so that the caller may continue to use it.
 *
 *   @param[in]  srcMasterConHandle		old recording Context Handle
 *   
 *   @param[in]  destDirectory			new recording directory specification
 *
 *   @param[in]  sourcePacket			position, within the old recording, of the Divide
 *
 *   @param[out] pDstMasterConHandle	if META_SUCCESS, set to new Master Context Handle
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupDivideRecord	(META_CONTEXT			srcMasterConHandle,
								 META_FILE_DIR			destDirectory,
								 META_PACKET_NUM		sourcePacket,
								 META_CONTEXT		   *pDstMasterConHandle);
#endif

#if	(!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
/** @brief Start Metadata files Conversion
 * 
 *   This function is called, from module meta_srv, to initiate conversion of the
 *   Metadata files for a recording.
 *   In response, it
 *	  1)	calls the Metadata Manager to prepare the data for conversion;
 *	  2)	calls the registered Converstion Handler.
 *   The Start/Stop semaphore is acquired at the start of this process, and
 *   released only at the end.
 *
 *   @param[in]  directoryHandle		platform-specific handle for opening files
 *   
 *   @param[in]  fnConvertEnd			function to report end of conversion process
 *
 *   @param[in]  fnConvertProgress		function to report conversion status periodically
 *
 *   @param[out] pMasterConHandle		if META_SUCCESS, set to Conversion's Master Context
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupStartConversion	(META_FILE_DIR				directoryHandle,
									 META_FN_CONVERT_END		fnConvertEnd,
									 META_FN_CONVERT_PROG		fnConvertProgress,
									 META_CONTEXT			   *pMasterConHandle);

#endif
/*===========================================================================*/
/** @brief  Truncate MDI files for an existing recording
 *
 * This function is called to truncate MDI information at a given offset.
 * The function will "fake" an append (without notifying MDI modules of a new
 * recording), and will immidiately close it, fixating the truncation.
 *
 * ** The backup descriptor file shouldn't exist when this function is called **
 *
 * @param[in] directoryHandle platform-specific handle, used to open all of the
 *							  Metadata files
 *
 * @param[in] connectionHandle	XTV Connection handle, identifying the activity
 *
 * @param[in] truncateOffset	packet at which to truncate the data. The MDI
 *								information	past that packet will no longer be
 *								used or provided during subsequent usage of
 *								the recording.
 *
 * @param[out] pDuration     The time of the last safe MDI index (in
 *							 milliseconds from the beginning of the recording)
 *
 * @return	META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupTruncateByPacketByDir(META_FILE_DIR		directoryHandle,
									META_PACKET_NUM		truncateOffset,
									META_TIME		   *pDuration);

/*===========================================================================*/
/** @brief Get a recording's safe duration, in msec
 *
 * This function receives the recorded file url, and returns the “safe”
 * duration of the recording. It will return the actual duration if there’s only
 * one XMD file (i.e.: the recording was closed properly), or else – it will return
 * the actual duration minus two flush periods (i.e.: if the duration is 1 hour,
 * and flush timer is fired every 30 seconds, the function will return 59 minutes).
 * The MW should decide what to do with this information, and may request to perform
 * “divide” of the MDI files.
 * If the recording was divided, the DIVIDE function will only create XMD file, thus
 * after the recovery performed by the ULC, the MetaRecordDivideByPacket will return
 * the same value as MetaGetDuration.
 *
 * @param[in] directoryHandle: The recording directory.
 *
 * @param[out] pLastTime The time of the last safe MDI index (in milliseconds
 *						 from the beginning of the recording)
 *
 * @param[out] pLastPacket Packet corresponding the duration time. Packet
 *						   number will be required for MetaSrvDivideFile.
 *
 * @return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaSupGetSafeLastTimeAndPacket (META_FILE_DIR		directoryHandle,
											 META_TIME		   *pLastTime,
											 META_PACKET_NUM   *pPacket);

/*===========================================================================*/
/** @brief Attach to Record to modify data
 *
 *   This function is called from module meta_srv, to attach to a (hopefully
 *   already Recording) Context in order to modify data in it.  If the desired
 *   recording isn't active, it is reopened for Append.
 *
 *   @param[in]  directoryHandle		platform-specific handle for opening files
 *
 *   @param[out] pMasterConHandle		if META_SUCCESS, set to new Master Context Handle
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupAttachRecordData	(META_FILE_DIR				directoryHandle,
									 META_CONTEXT			   *pMasterConHandle);

/*===========================================================================*/
/** @brief Get the last time and packet in Recording File
 *
 *   If the recording is active then the last rasp event is returned and if
 *   is not the last index entry is returned.
 *	 If no events have been received yet from the rasp, it will return
 *	 INVALID in both pTime and pPacketNumber.
 *   The function uses an already active record Context, if there is one;
 *   otherwise, it uses an already active play Context or opens a minimal Context
 *   for playback.
 *	 If this is called for an active recording, it records a time-based entry 
 *	 (assuming that one with the same packet number does not exist) at this 
 *   packet/time.
 *
 *   @param[in]  directoryHandle		platform-specific handle for opening files OR 0
 *
 *   @param[in]  connectionHandle	Xconnection for the Recording OR 0
 *
 *	Either directoryHandle or connectionHandle can be 0. Not both.
 *	If both have value, the function uses only directoryHandle.
 *
 *   @param[out] pTime		time (from start of recording) at new position, or
 *							INVALID if no rasp events have been received yet for
 *							this recording
 *								if META_SUCCESS
 *
 *   @param[out] pTime		packet number at new position, or
 *							INVALID if no rasp events have been received yet for
 *							this recording
 *								if META_SUCCESS
 *
 *   @return META_SUCCESS if successful and a value for
 *							pPacketNumber has been returned,
 *							failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupGetLastTimeAndPacket(META_FILE_DIR		directoryHandle,
										XCONNECTION			connectionHandle,
										XBOOL				bRecordEntry,
										META_TIME			*pTime,
										META_PACKET_NUM		*pPacketNumber);

/*===========================================================================*/
/** @brief Convert Time in Recording File
 *
 *   This function is called from module meta_srv, to convert a time offset in a
 *   recording.  The function uses an already active Context, if there is one;
 *   otherwise, it opens a minimal Context for playback.  All of this is done
 *   under the Context Control semaphore, so as not to interfere with any new
 *   or already active recording or playback of the same recording.
 *
 *   @param[in]  directoryHandle		platform-specific handle for opening files
 *   
 *   @param[in]  timeOrigin				constant indicating origin for timeOffset:
 *
 *   @param[in]  timeOffset				new position, relative to timeOrigin
 *											META_ORIGIN_RECORD_BEGIN
 *											META_ORIGIN_FILE_BEGIN
 *											META_ORIGIN_END
 *											META_ORIGIN_FORWARD
 *											META_ORIGIN_BACKWARD
 *
 *   @param[out] pNewTime				time (from start of recording) at new position,
 *											if META_SUCCESS
 *
 *   @param[out] pPacketNumber			packet number at new position,
 *											if META_SUCCESS
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupConvertFileTime	(META_FILE_DIR				directoryHandle,
									 int						timeOrigin,
									 META_TIME					timeOffset,
									 META_TIME				   *pNewTime,
									 META_PACKET_NUM		   *pPacketNumber);

#if	(!defined META_BUILD_HN_CLIENT) && (defined META_BUILD_LEGACY)
/*===========================================================================*/
/** @brief Convert Playing program packet
 *
 * This function is called to convert a packet, to an absolute (from the start
 * of the recording) time and packet number.
 *
 * @param[in]		directoryHandle		platform-specific handle for opening files
 *
 * @param[in]		packetNumber		new position
 *
 * @param[out]		pTime			  time (from start of recording) at new position,
 *									  if META_SUCCESS or META_WARN_AFTER_END
 *									  or META_WARN_BEFORE_BEGIN
 *
 * @param[out]		pNewPacketNumber  packet number at new position,
 *									  if META_SUCCESS or META_WARN_AFTER_END
 *									  or META_WARN_BEFORE_BEGIN
 *
 * @return			  META_SUCCESS if successful and a value for the given
 *						  packet has been returned;
 * 
 * @return			  META_WARN_AFTER_END if the packet specified
 *						  passed the last packet
 *
 * @return			  META_WARN_BEFORE_BEGIN if the packet specified is before
 *						  the first packet
 *
 * @return			  failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupConvertFilePacket   (META_FILE_DIR				directoryHandle,
										META_PACKET_NUM		        packetNumber,
										META_TIME                  *pTime,
										META_PACKET_NUM            *pNewPacketNum);

#endif

/*===========================================================================*/
/** @brief Get transport packet size in Recording File
 *
 *   This function is called from module meta_srv, to obtain packet sise in a
 *   recording.  The function uses an already active Context, if there is one;
 *   otherwise, it opens a minimal Context for playback.  All of this is done
 *   under the Context Control semaphore, so as not to interfere with any new
 *   or already active recording or playback of the same recording.
 *
 *   @param[in]  directoryHandle		platform-specific handle for opening files
 *
 *   @param[out] pLen					transport packet in bytes
 *								            if META_SUCCESS
 *
 *   @return META_SUCCESS if successful and a value for
 *						  pPacketNumber has been returned,
 *						  failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupGetPacketSizeByDir(META_FILE_DIR				directoryHandle,
									  unsigned int			   *pLen);

/*===========================================================================*/
/** @brief Get transport packet size in Recording File
 *
 *   This function is called to get the transport packet size in bytes,
 *   after checking the transport type according to the given 
 *   play context handle.
 * 
 *   @param[in]		playConHandle		Play Context handle
 *
 *   @param[out]	pLen				transport packet in bytes
 *								        if META_SUCCESS
 *
 *   @return META_SUCCESS if successful and a value for
 *						  pPacketNumber has been returned,
 *						  failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupGetTransportPacketSize(META_CONTEXT		playConHandle,
										  unsigned int		*pLen);

#if	((!defined META_BUILD_HN_CLIENT) && ((defined META_BUILD_LEGACY) || (defined META_BUILD_MHA)))
/*===========================================================================*/
/** @brief Get video encoding type in Recording File
 *
 *   This function is called from module meta_srv, to obtain video encoding type in a
 *   recording.  The function uses an already active Context, if there is one;
 *   otherwise, it opens a minimal Context for playback.  All of this is done
 *   under the Context Control semaphore, so as not to interfere with any new
 *   or already active recording or playback of the same recording.
 *
 *   @param[in]  directoryHandle		platform-specific handle for opening files
 *
 *   @param[out] pVEncType				video encoding type
 *										    if META_SUCCESS
 *
 *   @return META_SUCCESS if successful and a value for
 *						  pPacketNumber has been returned,
 *						  failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupGetVideoEncodingTypeByDir(META_FILE_DIR				directoryHandle,
											 XSTREAM_ENCODING_TYPE	   *pVEncType);

#endif
/*===========================================================================*/
/** @brief get a specific assignment for a given time offset
 *
 *   This function is called by meta_srv to get the UTC time when this is a fusion 
 *   platform. This is the only use of this function currently.
 *
 *   @param[in]  directoryHandle		platform-specific handle for opening files
 *
 *   @param[in]  variableHandle		
 *
 *   @param[in]  timeOrigin		
 *
 *   @param[in]  timeOffset		
 *
 *   @param[out] pDataBuffer				
 *
 *   @param[out] pDataLength				
 *
 *   @param[out] pAssignTime				
 *
 *   @return META_SUCCESS META_SUCCESS if successful 
 *							failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupGetUtcAssignByTime (META_FILE_DIR	directoryHandle,
											int				timeOrigin,
											META_TIME		timeOffset,
		   									XULONG          dataBufferLen,
											const char	   *pDataBuffer,
											XULONG         *pDataLength,
											META_TIME	   *pAbsTimeOffset,
											META_TIME      *pAssignTime);

#if	(!defined META_BUILD_HN_CLIENT) && (defined META_BUILD_LEGACY)
/*===========================================================================*/
/** @brief Cut start of recording
 *
 *   This function is called to remove the Metadata associated with the beginning
 *   of a recording.  It calls a function to do this, after calling all
 *   functions that have been registered for notification of this.
 *
 *   @param[in]  masterConHandle		Master Context handle
 *
 *   @param[in]  packetNumber			point before which to remove Metadata
 *										    if META_SUCCESS
 *
 *   @return META_SUCCESS if no errors encountered,
 *						  failure status if there were
 *
 */
/*===========================================================================*/
META_STATUS MetaSupCutRecordStart	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		packetNumber);

#endif
/*===========================================================================*/
/** @brief Perform Record Stop services
 *
 *   This function is called from module meta_prp, when a recording is stopped.
 *
 *   @param[in]  masterConHandle		Metadata Context
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupStopRecord	(META_CONTEXT				masterConHandle);

/*===========================================================================*/
/** @brief Perform Record Free services
 *
 *   This function is called from module meta_prp, when a recording is freed.
 *
 *   @param[in]  masterConHandle		Metadata Context
 *   @param[in] prepareActivity		    The activity for which prepare is being called
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupFreeRecord	(META_CONTEXT				masterConHandle,
								 META_PREPARE_ACTIVITY		prepareActivity);

/*===========================================================================*/
/** @brief Perform Record Close services
 *
 *   This function is called from module meta_prp, when a recording is closed.
 *
 *   @param[in]  masterConHandle		Metadata Context
 *
 *   @param[in]  actionType				Action type of recording to close
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupCloseRecord	(META_CONTEXT				masterConHandle,
										META_ACTION_TYPE			actionType);

/*===========================================================================*/
/** @brief Perform Playback Stop services
 *
 *   This function is called from module meta_prp, when a playback is stopped.
 *
 *   @param[in]  playConHandle			Metadata Context
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupStopPlayback	(META_CONTEXT				playConHandle);

/*===========================================================================*/
/** @brief Perform Playback Free services
 *
 *   This function is called from module meta_prp, when a playback is freed.
 *
 *   @param[in]  playConHandle			Metadata Context
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupFreePlayback	(META_CONTEXT				playConHandle);

/*===========================================================================*/
/** @brief Perform Playback Close services
 *
 *   This function is called from module meta_prp, when a playback is closed.
 *
 *   @param[in]  playConHandle			Metadata Context
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupClosePlayback	(META_CONTEXT				playConHandle);

#if	(!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
/** @brief Stop Metadata files Conversion
 *
 *   This function is called, from module meta_srv, to stop an active conversion
 *   that was started by a call to MetaSupStartConversion.  In response, it calls
 *   the registered Converstion Handler to stop the conversion.
 *
 *   @param[in]  masterConHandle		Metadata Context of Conversion
 *
 *   @param[in]  resumeLater			True if we may resume later from where we are
 *											leaving off now, False if not
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupStopConversion	(META_CONTEXT			masterConHandle,
									 XBOOL					resumeLater);
#endif

/*===========================================================================*/
/** @brief Abort a Record session
 *
 *   The description of MetaAbortRecord is no more valid - this function call
 *   to inform the Record driver that error was occurred in the system and the
 *   record driver should decide what to do according to the error type that it
 *   can get from the Metadata.
 * 
 *   @param[in]  masterConHandle	Master Context Handle
 * 
 *   @param[in]  errorType			error type to be reported
 * 
 *   @param[in]  errorStatus		error status to be reported
 * 
 *   @param[in]  packetNumber		packet number within the Recording,
 *										or 'Invalid Value' if not available
 *
 *   @param[in]  errorTime			time within the Recording,
 *										or META_MAX_TIME if not available
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaReportRecordError(	META_CONTEXT			masterConHandle,
									META_ERROR_TYPE		errorType,
									META_STATUS			errorStatus,
									META_PACKET_NUM		packetNumber,
									META_TIME				errorTime,
									META_ERROR_REASON		errorReason);

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
/** @brief Returns the latest RASP HIGH error for the context
 *
 *   This function is called as the result to MetaAbortRecord call, to allow MW
 *   to know the exact nature of the error.
 *
 *   @param[in]     masterConHandle		Context for which the information is required
 *   @param[out]    pErrorReason		The latest error for the requested context will be
 *										returned
 *   @return       META_SUCCESS if successful,
 *   @return       META_FAIL_INVALID_CONTEXT if the required context is
 *											 not valid
 *   @return       META_FAILURE if the pErrorReason is NULL.
 */
/*===========================================================================*/
META_STATUS MetaSupGetLastError (META_CONTEXT	masterConHandle,
								 META_ERROR_REASON *pErrorReason);

#endif

/*===========================================================================*/
/** @brief Abort a Play session
 *
 *   This function is called, from within the Metadata, to request that a Play
 *   session be aborted.  This is done by calling the Play Driver's error
 *   notification functions.
 * 
 *   @param[in]  playConHandle		Play Context Handle
 * 
 *   @param[in]  errorType			error type to be reported
 * 
 *   @param[in]  errorStatus		error status to be reported
 * 
 *   @param[in]  packetNumber		packet number within the Recording,
 *										or 'Invalid Value' if not available
 *
 *   @param[in]  errorTime			time within the playback,
 *										or META_MAX_TIME if not available
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaReportPlayError(	META_CONTEXT			playConHandle,
									META_ERROR_TYPE			errorType,
									META_STATUS				errorStatus,
									META_PACKET_NUM			packetNumber,
									META_TIME				errorTime);

#ifdef HR20
/*===========================================================================*/
/** @brief Advise on upcoming distant position jump
 *
 *   This function is called from the Play Driver, via meta_rpl, to give advanced
 *   warning on an upcoming jump to a distant position.
 *
 *   The function passes the advise to the task, which in turn passes it to all functions
 *   that have been registered to receive it.
 * 
 *   @param[in]  playConHandle		Handle of the Playing Context
 * 
 *   @param[in]  rangeStart			start of distant range
 * 
 *   @param[in]  rangeLength		number of bytes in distant range
 *
 *   @return META_SUCCESS if successful,
 *
 */
/*===========================================================================*/
META_STATUS MetaSupAdviseRange	(META_CONTEXT			playConHandle,
								 META_PACKET_NUM		rangeStart,
								 META_PACKET_NUM		rangeLength);
#endif

/*===========================================================================*/
/** @brief Request a range for Playback
 *
 *   This function is called from the Play Driver, via meta_rpl, to request index
 *   entries from a specific position.
 * 
 *   @param[in]   playConHandle				Handle of the Playing Context
 * 
 *   @param[in]   requestedEntryCount		The number of entries requested
 * 
 *   @param[in]   type						The entry type
 * 
 *   @param[in]   pCondition				Additional conditions for the query
 * 
 *   @param[in]   pPacketNum				query position
 * 
 *   @param[out]  pEntryArray				-> entry array
 * 
 *   @param[out]  pReturnedEntryCount   	-> number of suitable entries returned
 * 
 *   @param[out]  pPolulatedEntryCount      -> number of entries actually available in the array
 *
 *   @return META_SUCCESS   if successful,
 *							other failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupGetNextEntriesByTypePacketNum	(META_CONTEXT			playConHandle,
													 unsigned int			requestedEntryCount,
													 META_ENTRY_TYPE		type,
													 META_CONDITION        *pCondition,
													 META_PACKET_NUM	   *pPacketNum,
													 META_ENTRY			   *pEntryArray,
													 unsigned int		   *pReturnedEntryCount,
													 unsigned int		   *pPolulatedEntryCount);

/*===========================================================================*/
/** @brief Request a range for Playback
 *
 *   This function is called from the Play Driver, via meta_rpl, to request index
 * entries from a specific position.
 * 
 *   @param[in]   playConHandle			Handle of the Playing Context
 * 
 *   @param[in]   requestedEntryCount	The number of entries requested
 * 
 *   @param[in]   type					The entry type
 * 
 *   @param[in]   pCondition             Additional conditions for the query
 * 
 *   @param[in]   pPacketNum			query position
 * 
 *   @param[out]  pEntryArray			-> entry array
 * 
 *   @param[out]  pReturnedEntryCount	-> number of entries returned
 * 
 *   @param[out]  pPopulatedEntryCount  -> number of entries actually available in the array
 *
 *   @return META_SUCCESS   if successful,
 *							other failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupGetPreviousEntriesByTypePacketNum	(META_CONTEXT			playConHandle,
														 unsigned int			requestedEntryCount,
														 META_ENTRY_TYPE		type,
														 META_CONDITION        *pCondition,
														 META_PACKET_NUM	   *pPacketNum,
														 META_ENTRY			   *pEntryArray,
														 unsigned int		   *pReturnedEntryCount,
														 unsigned int		   *pPopulatedEntryCount);

#ifdef HR20
/*===========================================================================*/
/** @brief Set range mode for Playback.
 *
 *   This function is called from the Play Driver, via meta_rpl, to set the mode
 *   for preparing and reporting the playback range.
 *
 *   The function passes the request to the task, which in turn passes it to all
 *   functions that have been registered to receive it.  The extra step ensures
 *   that the request is not processed before a Set Playback Position call that
 *   preceded it.
 * 
 *   @param[in]   playConHandle		Handle of the Playing Context
 * 
 *   @param[in]   mode				playback range mode
 *
 *   @return META_SUCCESS   if successful,
 *
 */
/*===========================================================================*/
META_STATUS MetaSupSetPlaybackRangeMode	(META_CONTEXT				playConHandle,
										 META_PLAYBACK_RANGE_MODE	mode);

#endif
#ifdef META_BUILD_LEGACY
/*===========================================================================*/
/** @brief Request a range for Playback
 *
 *   This function is called from the Play Driver, via meta_rpl, to request that
 *   the Metadata make a specified Range of the recording available for Playback.
 *
 *   The function passes the request to the task, which in turn passes it to all
 *   functions that have been registered to receive it.  The extra step ensures
 *   that the request is not processed before a Set Playback Position call that
 *   preceded it.
 * 
 *   @param[in]   playConHandle		Handle of the Playing Context
 * 
 *   @param[in]   rangeStart		start of requested range
 * 
 *   @param[in]   rangeLength		number of bytes in requested range
 *
 *   @return META_SUCCESS   if successful,
 *
 */
/*===========================================================================*/
META_STATUS MetaSupNotifyPlayRangeRequest	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		rangeStart,
										 META_PACKET_NUM		rangeLength);
#endif

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
/** @brief Report Playback speed and direction
 *
 *   This function is called from the Play Driver, via meta_rpl, to report that it
 *   will now start Playing the specified Context at the specified speed.
 *
 *   The function passes the report to the task, which in turn passes it to all
 *   functions that have been registered to receive it.  The extra step ensures
 *   that the report is not processed before a Set Playback Position call that
 *   preceded it.
 * 
 *   @param[in]   playConHandle		Handle of the Playing Context
 * 
 *   @param[in]   playbackSpeed		new speed, in multiples of 1/1000 normal speed;
 *										sign indicates direction
 *
 *   @return META_SUCCESS   if successful,
 *
 */
/*===========================================================================*/
META_STATUS MetaSupNotifyPlaySpeedReport	(META_CONTEXT			playConHandle,
											 int					playbackSpeed);
#endif

/*===========================================================================*/
/** @brief Assignment Notification Function scheduler
 *
 * This function is called at Playback time, when a new Assignment to a
 * Variable goes into effect.  The function responds by passing the parameters
 * to the task, for callback to the requested Assignment Notification Function.
 *
 * This extra step is necessary because an Assignment Notification Function
 * should be called on another task. In addition it cannot retrieve information
 * about the Assignment in the same task context.
 *
 * @param[in] playConHandle		Play Context number
 * @param[in] variableHandle	the Variable with the new Assignment
 * @param[in] assignHandle		the Variable's new Assignment
 * @param[in] fnAssignNotify	the Assignment Notification Callback function
 *
 * @return		META_SUCCESS if successful,
 */
/*===========================================================================*/
META_STATUS MetaSchedAssignNotify(	META_CONTEXT				playConHandle,
									META_VARIABLE				variableHandle,
									META_ASSIGNMENT				assignHandle,
									META_FN_ASSIGN_NOTIFY		fnAssignNotify);

/*===========================================================================*/
/** @brief buffer Notification Function scheduler
 *
 * This function is called at Playback time, when a new Assignment 
 * goes into buffer.  The function responds by passing the parameters
 * to the task, for callback to the requested Assignment Notification Function.
 *
 * This extra step is necessary because an Buffer Notification Function
 * should be called on another task.
 *
 * @param[in] playConHandle		Play Context number
 * @param[in] variableHandle	the Variable with the new Assignment
 * @param[in] fnBufferNotify	the Assignment Notification Callback function
 *
 * @return		META_SUCCESS if successful,
 */
/*===========================================================================*/
META_STATUS MetaSchedBufferNotify	(META_CONTEXT				playConHandle,
									 META_VARIABLE				variableHandle,
									 META_FN_BUF_CHANGED_NOTIFY	fnBufferNotify);

/*===========================================================================*/
/** @brief Set Playing position by packet
 *
 *   This function is called to set the current position of a Playing program to
 *   the specified packet number.
 *
 *   The function sends a message to the task, which actually sets the position.
 * 
 *   @param[in]   playConHandle			Playing Context handle
 * 
 *   @param[in]   packetNumber			new position
 *
 *   @return META_SUCCESS   if successful,
 *							other failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupSetPlaybackPacket	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		packetNumber);

/*===========================================================================*/
/** @brief Set Playing position by time
 * 
 *   This function is called to set the current position of a Playing program to
 *   the specified time.
 *
 *   The function converts the time to a packet number and passes this in a
 *   message to the task, which actually sets the position.
 * 
 *   @param[in]    playConHandle		Playing Context handle
 * 
 *   @param[in]    playbackTime			new position, in milliseconds
 * 
 *   @param[out]   pPacketNumber		-> new position, in packets, unless NULL
 *
 *   @return META_SUCCESS   if successful,
 *							other failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupSetPlaybackTime	(META_CONTEXT			playConHandle,
									 META_TIME				playbackTime,
									 META_PACKET_NUM	   *pPacketNumber);

#if	(!defined META_BUILD_HN_CLIENT) && (defined META_BUILD_LEGACY)
/*===========================================================================*/
/** @brief Set Playing position by time for a given type of entry
 *
 *   This function is called to set the current position of a Playing program to
 *   the given type of entry before the specified time.
 *
 *   The function converts the time to a packet number and passes this in a
 *   message to the task, which actually sets the position.
 *
 *   @param[in]    playConHandle		Playing Context handle
 * 
 *   @param[in]    playbackTime			new position, in milliseconds
 * 
 *   @param[in]    type					the entry type
 * 
 *   @param[out]   pEntry				-> the chosen entry if META_SUCCESS or META_WARN_AFTER_END
 *											or META_WARN_BEFORE_BEGIN
 *
 *   @return META_SUCCESS if entry for the given time is returned,
 *
 *   @return META_WARN_BEFORE_BEGIN if entry is returned but the given time
 *									is before the first entry or before the cut point, or the
 *									first suitable entry is after the given time.
 *
 *   @return META_WARN_AFTER_END if entry is returned but the given time
 *								 is after the last suitable entry
 *
 *   @return META_FAIL_INDEX_ENTRY_NOT_FOUND if the requested type was not found
 *											 failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupSetPlaybackTimeByType   (META_CONTEXT			playConHandle,
											META_TIME				playbackTime,
											META_ENTRY_TYPE			type,
											META_ENTRY			   *pEntry);
#endif

#if	(!defined META_BUILD_HN_CLIENT) && (defined META_BUILD_LEGACY)
/*===========================================================================*/
/** @brief Get Playing position by time for a given type of entry
 *
 * This function is called to get the position of a Playing program to
 * the given type of entry before the specified time.
 *
 * The function does the same as MetaSupSetPlaybackTimeByType but it does not
 * actually set the position.
 *
 * @param[in]		contextHandle			Playing Context handle
 *
 * @param[in]		playbackTime			new position, in milliseconds
 *
 * @param[in]		type					the entry type
 *
 * @param[out]		pEntry		-> the chosen entry if META_SUCCESS or META_WARN_AFTER_END
 *								   or META_WARN_BEFORE_BEGIN
 *
 * @return			META_SUCCESS if entry for the given time is returned,
 *
 * @return			META_WARN_BEFORE_BEGIN if entry is returned but the given time
 *					is before the first entry or before the cut point, or the
 *					first suitable entry is after the given time.
 *
 * @return			META_WARN_AFTER_END if entry is returned but the given time
 *					is after the last suitable entry
 *
 * @return		    META_FAIL_INDEX_ENTRY_NOT_FOUND if the requested type was not found
 *
 * @return			failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupGetPlaybackTimeByType   (META_CONTEXT            playConHandle,
											META_TIME				playbackTime,
											META_ENTRY_TYPE			type,
											META_ENTRY			   *pEntry);
#endif
/*===========================================================================*/
/** @brief Support for getting the next entries of a given type
 *
 *   This function returns the next entries of a given type from the current
 *   playback position
 *
 *   @param[in]    playConHandle		Playing Context handle
 * 
 *   @param[in]    requestedEntryCount	The number of entries requested
 * 
 *   @param[in]    type					the entry type
 * 
 *   @param[in]    packetNumber         the packet number from which to get the
 *											previous entry.
 *
 *   @param[out]   pEntryArray			-> entry array
 *		
 *   @param[out]   pReturnedEntryCount	-> number of entries returned
 *
 *   @return META_SUCCESS if successful,
 *
 */
/*===========================================================================*/
META_STATUS MetaSupGetNextEntriesByType   (META_CONTEXT		playConHandle,
								           unsigned int		requestedEntryCount,
									       META_ENTRY_TYPE	type,
										   META_PACKET_NUM  packetNumber,
									       META_ENTRY		*pEntryArray,
									       unsigned int		*pReturnedEntryCount);

/*===========================================================================*/
/** @brief Support for getting the previous entries of a given type
 *
 *   This function returns the entries of a given type at or preceding the current
 *   playback position
 *
 *   @param[in]    playConHandle		 Playing Context handle
 * 
 *   @param[in]    requestedEntryCount	 The number of entries requested
 * 
 *   @param[in]    type					 the entry type
 * 
 *   @param[in]    packetNumber          the packet number from which to get the
 *                              			 previous entry.
 *
 *   @param[out]   pEntryArray		      -> entry array
 *		
 *   @param[out]   pReturnedEntryCount	  -> number of entries returned
 *
 *   @return META_SUCCESS if successful,
 *
 */
/*===========================================================================*/
META_STATUS MetaSupGetPreviousEntriesByType   (META_CONTEXT		playConHandle,
										       unsigned int		requestedEntryCount,
										       META_ENTRY_TYPE	type,
											   META_PACKET_NUM  packetNumber,	
										       META_ENTRY		*pEntryArray,
										       unsigned int		*pReturnedEntryCount);

/*===========================================================================*/
/** @brief Convert Playing program time
 *
 *   This function is called to convert a time, relative to the specified origin,
 *   to an absolute (from the start of the recording) time and packet number.
 *
 *   @param[in]    playConHandle		Handle of the Playing Context
 * 
 *   @param[in]    timeOrigin			constant indicating origin for timeOffset:
 * 
 *   @param[in]    timeOffset			new position, relative to timeOrigin
 *											META_ORIGIN_RECORD_BEGIN
 *											META_ORIGIN_FILE_BEGIN
 *											META_ORIGIN_END
 *											META_ORIGIN_FORWARD
 *											META_ORIGIN_BACKWARD
 *
 *   @param[out]   pNewTime			     time (from start of recording) at new position,
 *							             if META_SUCCESS
 *		
 *   @param[out]   pPacketNumber		packet number at new position,
 *							            if META_SUCCESS
 *
 *   @return META_SUCCESS if successful and values for
 *						  pNewTime and pPacketNumber have been returned,
 *						  failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupConvertTime	(META_CONTEXT			playConHandle,
								 int					timeOrigin,
								 META_TIME				timeOffset,
								 META_TIME			   *pNewTime,
								 META_PACKET_NUM	   *pPacketNumber);

#ifdef META_BUILD_MHA
/*===========================================================================*/
/** @brief Convert Playing program time by a given cFile dir name
*
*   This function is called to convert a time, relative to the specified origin,
*   to an absolute (from the start of the recording) time and packet number.
*
*   @param[in]    cFileDirName		cFile dir name
* 
*	@param[in]    playConHandle		Handle of a minimal Playing Context
*
*   @param[in]    timeOrigin		constant indicating origin for timeOffset:
* 
*   @param[in]    timeOffset		new position, relative to timeOrigin
*											META_ORIGIN_RECORD_BEGIN
*											META_ORIGIN_FILE_BEGIN
*											META_ORIGIN_END
*											META_ORIGIN_FORWARD
*											META_ORIGIN_BACKWARD
*
*   @param[out]   pNewTime			time (from start of recording) at new position,
*							        if META_SUCCESS
*		
*   @param[out]   pPacketNumber		packet number at new position,
*							            
*   @return META_SUCCESS if successful and values for
*						  pNewTime and pPacketNumber have been returned,
*						  failure status otherwise
*
*/
/*===========================================================================*/
META_STATUS MetaSupConvertTimeByCfileDirName(char					*cFileDirName,
											 META_CONTEXT			playConHandle,
											 int					timeOrigin,
											 META_TIME				timeOffset,
											 META_TIME			   *pNewTime,
											 META_PACKET_NUM	   *pPacketNumber);
#endif

/*===========================================================================*/
/** @brief Convert Playing program packet
 *
 * This function is called to convert a packet, to an absolute (from the start
 * of the recording) time and packet number.
 *
 * @param[in]		playConHandle		Handle of the Playing Context
 *
 * @param[in]		packetNumber		new position
 *
 * @param[out]		pTime			  time (from start of recording) at new position,
 *									  if META_SUCCESS or META_WARN_AFTER_END
 *									  or META_WARN_BEFORE_BEGIN
 *
 * @param[out]		pNewPacketNumber  packet number at new position,
 *									  if META_SUCCESS or META_WARN_AFTER_END
 *									  or META_WARN_BEFORE_BEGIN
 *
 * @return			  META_SUCCESS if successful and a value for the given
 *						  packet has been returned;
 * 
 * @return			  META_WARN_AFTER_END if the packet specified
 *						  passed the last packet
 *
 * @return			  META_WARN_BEFORE_BEGIN if the packet specified is before
 *						  the first packet
 *
 * @return			  failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupConvertPacket (META_CONTEXT        playConHandle,
                                  META_PACKET_NUM     packetNumber,
                                  META_TIME          *pTime,
                                  META_PACKET_NUM    *pNewPacketNumber);


#ifdef META_BUILD_ES_PES_INDEXING
/*===========================================================================*/
/** @brief	Convert a given PTS to Time and Packet                                 
 *
 *  This function is called by the Media Streamer during playback to convert PTS to time/packet.
 * 
 *	@param[in] playConHandle			Handle of the Context (play handle)
 *	@param[in] pPts					Pointer to the PTS value to convert
 *	@param[in] origin					Origin from where to begin the search.  Currently only 
 *									META_PLAYBACK_ORIGIN_INJECTION_POSITION is supported.
 *	@param[in] pTimeOffset			Pointer to time relative to origin (pos/neg) from which to begin the search.
 *									Only one of pTimeOffset and pPacketOffset may (and must) have a value,  
 *									so if this is not NULL, then pPacketOffset must be NULL.  Currently the only 
 *									valid value is 0.
 *	@param[in] pPacketOffset			Pointer to packet relative to origin (pos/neg) from which to begin the search.
 *									Only one of pTimeOffset and pPacketOffset may (and must) have a value, so 
 *									 if this is not NULL, then pTimeOffset must be NULL.  Currently the only valid 
 *									value is 0.
 *	@param[in] isSearchForward			XTRUE=search forwards (towards higher packet numbers), 
 *									XFALSE=search backward (towards lower packet numbers).  
 *									Currently only XFALSE is supported.
 *	@param[in] maxSearchTime			Limit (in milli) for how far from the search start point (origin +/- 
 *									p[Time][Packet]Offset) the search for the PTS will be conducted
 *	@param[out] pOutTime				The time (in milli) corresponding to pPts
 *	@param[out] pOutPacketNumber		The packet number corresponding to pPts
 *
 *	@return				META_SUCCESS if successful  
 *						failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupConvertPtsToTimeAndPacket (
						META_CONTEXT        	playConHandle,
					   	META_PTS               	*pPts,
					   	META_PLAYBACK_ORIGIN     origin,					   
					   	META_TIME           	*pTimeOffset, 
					   	META_PACKET_NUM     	*pPacketOffset, 
					   	XBOOL               	isSearchForward, 
					   	XULONG					maxSearchTime,
					   	META_TIME          		*pOutTime,
					   	META_PACKET_NUM    		*pOutPacketNumber);

#endif
#ifdef HR20
/*===========================================================================*/
/** @brief Acquire minimal jump distance for advise mode
 *
 *   This function is called to acquire the min distance for jumping in between
 *   I frames during trick modes for which Advise Range mode should be used.
 *   It calls registerf Min Jump Handler function to retreive the information.
 *
 *   @param[in]    playConHandle		Handle of the Playing Context
 *
 *   @param[out]   pMinJump				pointer to min jump value
 *   @return       META_SUCCESS if successful,
 *
 */
/*===========================================================================*/
META_STATUS MetaSupGetAdviseModeMinJump	(META_CONTEXT			playConHandle,
										 META_TIME			   *pMinJump);
#endif

/*===========================================================================*/
/** @brief Return current Playing position
 *
 *   This function is called to get the current position of a Playing program.
 *   Both the packet number and time may be returned; but if either is null, it
 *   won't be.
 *
 *   @param[in]    playConHandle	    Play Context Handle
 *
 *   @param[out]   pCurrentPacket		packet number at current position,							           
 *
 *   @param[out]   pCurrentTime		    time at current position,
 *										if META_SUCCESS
 *
 *   @return       META_SUCCESS if successful,failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupGetPlaybackPosition	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM	   *pCurrentPacket,
										 META_TIME			   *pCurrentTime);

/*===========================================================================*/
/** @brief record state notification function
 *	  
 *  @param[in] masterConHandle		A handle for a metadata context
 *  @param[in] state				
 *  @param[in] status				
 *  @param[in] errorType				
 *  @param[in] packetNumber				
 *  @param[in] packetTime
 *
 *  @return META_SUCCESS on success, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaSupRecordNotify	(META_CONTEXT			masterConHandle,
								 META_CONTEXT_STATE		state,
								 META_STATUS			status,
								 META_ERROR_TYPE		errorType,
								 META_PACKET_NUM		packetNumber,
								 META_TIME				packetTime);

#if 0
/*
	This function never called
*/
/*===========================================================================*/
/** @brief play state notification function
 *	  
 *  @param[in] playConHandle		A handle for a metadata context
 *  @param[in] state				
 *  @param[in] status				
 *  @param[in] errorType				
 *
 *  @return META_SUCCESS on success, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaSupPlayNotify	(META_CONTEXT			playConHandle,
								 META_CONTEXT_STATE		state,
								 META_STATUS			status,
								 META_ERROR_TYPE		errorType);
#endif


#if	(!defined META_BUILD_HN_CLIENT) && (defined META_BUILD_LEGACY)
/*===========================================================================*/
/** @brief Report record has started
 *
 *   This function is called to report that MDI and RaspHigh are configured
 *   for record.  Record Driver may commence recording packets.
 *
 *   @param[in]    masterConHandle			Handle of the Record Context
 *
 *   @return       META_SUCCESS if successful,failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaReportRecordStarted	(META_CONTEXT			masterConHandle);
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
/** @brief Report record has stopped
 *
 *   This function is called to report that MDI and RaspHigh have completed their
 *   cleanup of a recording and that all resources have been freed (inc RASP device).
 *
 *   @param[in]    masterConHandle			Handle of the Record Context
 *
 *   @return       META_SUCCESS if successful,failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaReportRecordStopped	(META_CONTEXT			masterConHandle);

#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
/** @brief Report play has stopped
*
*   This function is called to report that MDI and RaspHigh have completed their
*   cleanup of a palyback and that all resources have been freed (inc RASP device).
*
*   @param[in]    masterConHandle			Handle of the Record Context
*
*   @return       META_SUCCESS if successful,failure status otherwise
*
*/
/*===========================================================================*/
META_STATUS MetaReportPlayStopped	(META_CONTEXT			playConHandle);

#endif

/*===========================================================================*/
/** @brief Report Playback range allowed by Verifier
 *
 *   This function is called by the Verifier, to report the range within a
 *   program that may be played, from the CA point of view.  This information is
 *   passed along to the application.
 *
 *   @param[in]    playConHandle			Handle of the Playing Context
 *   @param[in]    startPacketNumber		start of the range that may be played
 *   @param[in]    endPacketNumber			end of the range that may be played
 *
 *   @return       META_SUCCESS if successful,failure status otherwise
 *
 *   @pre This function assumes that it is called with the start/stop
 *   semaphore already acquired.
 *
 */
/*===========================================================================*/
META_STATUS MetaReportVerifierRange	(META_CONTEXT			playConHandle,
									 META_PACKET_NUM		startPacketNumber,
									 META_PACKET_NUM		endPacketNumber);

#if	(!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
/** @brief Report progress of Conversion
 *
 *   This function is called, by the Conversion Handler, to report how far a
 *   Metadata Conversion has gone.  The Conversion Progress notification function
 *   (if any) is called.
 *
 *   @param[in]    masterConHandle			Handle of the Conversion Context
 *   @param[in]    conversionPacket		packet number of Conversion offset
 *   @param[in]    conversionStatus		completion status of the Conversion
 *
 *   @return       META_SUCCESS if successful,failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaRepConversionProgress	(META_CONTEXT			masterConHandle,
										 META_PACKET_NUM		conversionPacket,
										 META_STATUS			conversionStatus);
#endif

#if	(!defined META_BUILD_HN_CLIENT) && (defined HR20)
/*===========================================================================*/
/** @brief Report end of Conversion
 *
 *   This function is called, by the Conversion Handler, to report the end of a
 *   Metadata Conversion.  The appropriate Meta Manager function is called to
 *   close the Conversion files, and the Conversion End notification function (if
 *   any) is called.
 *
 *   @param[in]    masterConHandle			Handle of the Conversion Context
 *   @param[in]    conversionStatus		completion status of the Conversion
 *
 *   @return       META_SUCCESS if successful,failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaRepConversionEnd	(META_CONTEXT			masterConHandle,
									 META_STATUS			conversionStatus);

#endif
/*===========================================================================*/
/** @brief Attach to a Context, for Record
 *
 *   This function "attaches" to a Context.  The Context's Record
 *   will not be stopped until all "attached" parties have "detached" themselves.
 *
 *** This function assumes that it is called with the Start/Stop semaphore
 *** already acquired.  This is because it is likely to be called from the Open
 *** Notification Functions, and these are called (above) with that semaphore.
 *
 *   @param[in]    masterConHandle			Master Context number
 *
 *   @return       META_SUCCESS if successful,failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaRecordAttach	(META_CONTEXT			masterConHandle);

/*===========================================================================*/
/** @brief Attach to a Context, for Play
 *
 *   This function "attaches" to a Context.  The Context's Playback
 *   will not be stopped until all "attached" parties have "detached" themselves.
 *
 *** This function assumes that it is called with the Start/Stop semaphore
 *** already acquired.  This is because it is likely to be called from the Open
 *** Notification Functions, and these are called (above) with that semaphore.
 *
 *   @param[in]    playConHandle			Play Context number
 *
 *   @return       META_SUCCESS if successful,failure if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaPlayAttach	(META_CONTEXT			playConHandle);

/*===========================================================================*/
/** @brief Detach from a Context, for Record
 *
 *   This function "detaches" from a Context that the caller previously "attached"
 *   to.  If there are no other attachments of the record, the appropriate
 *   Meta Manager function is called to stop the Record.
 *
 *** Unlike MetaRecord/PlayAttach above, this function does *not* assume that it
 *** is called with the Start/Stop semaphore already acquired.
 *
 *   @param[in]    masterConHandle		Master Context number
 *   @param[in]    actionType			actionType of the recording to detach
 *									(ie PDL, GC, RECORD)
 *
 *   @return       META_SUCCESS if successful,failure if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaRecordDetach	(META_CONTEXT			masterConHandle,
									 META_ACTION_TYPE		actionType);

/*===========================================================================*/
/** @brief Detach from a Context, for Play
 *
 *   This function "detaches" from a Context that the caller previously "attached"
 *   to.  If there are no other attachments of the play, the appropriate
 *   Meta Manager function is called to stop the Playback.
 *
 *** Unlike MetaRecord/PlayAttach above, this function does *not* assume that it
 *** is called with the Start/Stop semaphore already acquired.
 *
 *   @param[in]    playConHandle		Play Context number
 *
 *   @return       META_SUCCESS if successful,failure if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaPlayDetach	(META_CONTEXT			playConHandle);

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
/** @brief Get PMT data for a specific offset
 *
 *   This function is called by meta_rpl, to get PMT data relevant to a 
 *  specifc time offset.
 *
 *   @param[in]    playConHandle	    Play Context Handle
 *	
 *   @param[in]    pmtVarName			the variable name of the PMT
 *
 *   @param[in]	   timeOrigin			the origin from where to calculate the offset
 *
 *   @param[in]    timeOffset			the time offset for which to get the PMT
 *
 *   @return       META_SUCCESS or META_WARN_AFTER_END or META_WARN_BEFORE_BEGIN 
 *			if successful, failure status otherwise.
 *
 */
/*===========================================================================*/
META_STATUS MetaSupGetPmtByTime	(META_CONTEXT			playConHandle,
								 const char					*pmtVarName,
								 int					timeOrigin,
								 META_TIME				timeOffset);
#endif

/*===========================================================================*/
/** @brief Sends flush message
 *
 *   This function sends a message to call MetaUtlFlushAll when the flush
 *   timer function 'flushTimer' has been called in meta_alm.c.
 *
 *   @return       META_SUCCESS if sending of message was successful,
 *                 failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupFlushTimer (void);

/*===========================================================================*/
/** @brief Flush record buffer
 *
 *   This function by meta_srv functions in order to call MetaManFlushRecord
 *
 *   @param[in]    masterConHandle	    Handle of the Record Context
 *
 *   @return       META_SUCCESS if flush was successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupFlushRecord(META_CONTEXT		masterConHandle);

/*===========================================================================*/
/** @brief Send message to task to perform record prepare services
 *
 *   This function is called from module meta_prp, when a recording is 
 *   prepared.
 *
 *   @param[in] masterConHandle		Master Context Handle {HANDLE}
 *   @param[in] prepareActivity		The activity for which prepare is being called
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupAsyncPrepareRecord	(META_CONTEXT			masterConHandle,
	 									 META_PREPARE_ACTIVITY	prepareActivity);

/*===========================================================================*/
/** @brief Send message to task to perform record run services
 *
 *   This function is called from module meta_prp, when a recording is 
 *   run.
 *
 *   @param[in] masterConHandle		Master Context Handle {HANDLE}
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupAsyncRunRecord	(META_CONTEXT		masterConHandle);

/*===========================================================================*/
/** @brief Send message to task to perform record stop services
 *
 *   This function is called from module meta_prp, when a recording is 
 *   stopped.
 *
 *   @param[in] masterConHandle		Master Context Handle {HANDLE}
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupAsyncStopRecord	(META_CONTEXT		masterConHandle);

/*===========================================================================*/
/** @brief Send message to task to perform record free services
 *
 *   This function is called from module meta_prp, when a recording is 
 *   freed.
 *
 *   @param[in] masterConHandle		Master Context Handle {HANDLE}
 *   @param[in] prepareActivity		The activity for which prepare is being called
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupAsyncFreeRecord	(META_CONTEXT			masterConHandle,
									 META_PREPARE_ACTIVITY	prepareActivity);

/*===========================================================================*/
/** @brief Send message to task to perform playback prepare services
 *
 *   This function is called from module meta_prp, when a playback is 
 *   prepared.
 *
 *   @param[in] playConHandle		Play Context Handle {HANDLE}
 *   @param[in] prepareActivity		The activity for which prepare is being called
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupAsyncPreparePlayback	(META_CONTEXT			playConHandle,
	 									 META_PREPARE_ACTIVITY	prepareActivity);

/*===========================================================================*/
/** @brief Send message to task to perform playback run services
 *
 *   This function is called from module meta_prp, when a playback is 
 *   run.
 *
 *   @param[in] playConHandle		Play Context Handle {HANDLE}
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupAsyncRunPlayback	(META_CONTEXT		playConHandle);

/*===========================================================================*/
/** @brief Send message to task to perform playback stop services
 *
 *   This function is called from module meta_prp, when a playback is 
 *   stopped.
 *
 *   @param[in] playConHandle		Play Context Handle {HANDLE}
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupAsyncStopPlayback	(META_CONTEXT		playConHandle);

/*===========================================================================*/
/** @brief Send message to task to perform playback free services
 *
 *   This function is called from module meta_prp, when a playback is 
 *   freed.
 *
 *   @param[in] playConHandle		Play Context Handle {HANDLE}
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupAsyncFreePlayback	(META_CONTEXT		playConHandle);


/*===========================================================================*/
/** @brief Invalidate the current position variable
 *
 *   @param[in] playConHandle		Play Context Handle {HANDLE}
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupInvalidateCurPos	(META_CONTEXT		playConHandle);

/*===========================================================================*/
/** @brief Update the current position variable in meta_var to point to the
 *			proper next/prev (beyond segment boundaries)
 *
 *   @param[in] playConHandle		Play Context Handle {HANDLE}
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupUpdateCurPos	(META_CONTEXT		playConHandle);

/*===========================================================================*/
/** @brief Send message to task to perform mblock refresh
 *
 *   This function is called from module meta_alm, when a mblock refresh timer 
 *   tick.
 *
 *   @param[in] userDataHandle		user data from timer
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupMblockRefreshTimerTick(XULONG userDataHandle);

/*===========================================================================*/
/** @brief Delete the MDI files from the given directory
 * 
 *   This function deletes the MDI files from the given directory.
 *  
 *	 @param[in] directoryHandle	the handle of the directory which contains
 *								the MDI files to delete
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaSupDeleteFiles(META_FILE_DIR    directoryHandle);

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
/** @brief get playback by directory, the boundaries of the playback includes 
*			the requested position (time or byte)
* 
*	This function looks for a real playback that includes the requested point 
*	in its boundaries. if there are no requested point or there is no any real 
*	playback with the “right” boundaries, use the minimal playback (of the record). 
*	If there isn't a minimal playback, open a new playback.
*
*	If an existing playback is returned (but not a new one), the attach count will be 
*	increased in order avoiding closing the playback by its creator while we 
*	are using it.
*
*	NOTE:	This function is intended for SHORT operations, if long operation are  
*			needed to be done by the playback, open a regular playback.
*  
*	@param[in] directoryHandle	the handle of the directory
*   @param[in]  dest_url				destination (use) for the data
*
*   @param[out] pPlayConHandle		if META_SUCCESS, set to new Play Context Handle
*   @param[out] pbNewPlayOpened		true if new playback was opened
*
*   @return META_SUCCESS if successful, failure status otherwise
*
*/
/*===========================================================================*/
META_STATUS MetaSupGetPlaybackByDirByTimeOrBytes(
									META_FILE_DIR	directoryHandle,
									META_URL		dest_url,
									XI64            absTime,
									XI64            bytes,
									META_CONTEXT	*pPlayConHandle,
									XBOOL			*pbNewPlayOpened);
#endif

#ifndef META_BUILD_HN_CLIENT
/*===========================================================================*/
/** @brief release a playback that received by MetaSupGetPlaybackByDir
* 
*   This function reduce the attach count if this playback use for other usages
*			and close the playback if it was no any other usage.
*	
*   @param[in] pPlayConHandle		Play Context Handle
*   @param[in] pbNewPlayOpened		true if the playback need to be closed
*									false if just need to decrease the attach count 
*
*   @return META_SUCCESS if successful, failure status otherwise
*
*/
/*===========================================================================*/
META_STATUS MetaSupReleasePlayback(	META_CONTEXT	playConHandle,
									XBOOL			bClosePlayback);
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief Show status for a Metadata Master Context
 *
 *   Show status for a Metadata Master Context
 *
 *   This function is called, for test purposes, to show the status of the module.
 *
 *   @param[in]    masterConHandle			Metadata Context for which to print status
 *   @param[in]    fullStat				indicates how much status info to print
 *
 *   @return       META_SUCCESS if successful,failure if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaSupPrintRecordStatus	(META_CONTEXT		masterConHandle,
										 int				fullStat);
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief Show status for a Metadata Play Context
 *
 *   Show status for a Metadata Play Context
 *
 *	 This function is called, for test purposes, to show the status of the module.
 *
 *   @param[in]    playConHandle		Metadata Context for which to print status
 *   @param[in]    fullStat				indicates how much status info to print
 *
 *   @return       META_SUCCESS if successful,failure if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaSupPrintPlayStatus	(META_CONTEXT		playConHandle,
									 int				fullStat);
#endif

/** @} 
    * End of group belonging
    */
#endif
