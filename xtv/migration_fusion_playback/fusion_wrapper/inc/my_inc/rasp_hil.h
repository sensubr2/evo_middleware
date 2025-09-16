/*===========================================================================*/
/** @mainpage   rasp_hil.h -- RASP High Level Component include file
 *
 * This file contains all definitions for the external interface to the RASP
 * High Level Component.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 * @author Stephane Khelifi
 *					
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/


#ifndef _H_RASP_HIL
#define _H_RASP_HIL

#include "xtvtypes.h"		/* Use standard XTV types. */
#include "rasp_com.h"	/* RASP Low Level definitions used in this file */

/*
  When this bit is set in the eventMask parameter to RaspAddPidFilter, the
  packet payload should be included in the corresponding call to fnNotifyEvent.
 */
#define EVENT_MASK_PAYLOAD		0x80000000

/*
	Define an invalid value for the Rasp High context handle 
	(the handle between the MDI and the Rasp high, see below RASP_HIGH_CONTEXT)
*/
#define RASP_NULL_HANDLE        0

/******************** TYPE DEFINITIONS ****************************************/

/*
	Rasp High context handle is the handle between the MDI and the Rasp high.
*/
typedef XULONG				RASP_HIGH_CONTEXT;	

typedef enum
{
	RHI_OPEN_ID,
	RHI_PREPARE_ID,
	RHI_RUN_ID,
	RHI_STOP_ID,
	RHI_FREE_ID,
	RHI_CLOSE_ID,
	RHI_ERROR,
	RHI_GET_LOCK_EXISTING_RASP_ID
} RHI_NOTIFY_ID;

typedef enum
{
	RHI_WHAT_MSG,
	RHI_FATAL_MSG,
	RHI_ERROR_MSG,
	RHI_WARN_MSG,
	RHI_DEBUG_MSG,
	RHI_DEBUG_ALL_MSG
} RHI_DEBUG_ID;

typedef enum
{
	RHI_SUCCESS,
	RHI_FAILURE,
	RHI_ABORT_CONNECTION,
	RHI_ABORT_DEVICE_FATAL_ERROR,	/*!< @brief  will be translated to META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE */
	RHI_ABORT_DEVICE_ERROR,			/*!< @brief  will be translated to META_ERROR_REASON_LOW_LEVEL_DRIVER_FAILURE */
	RHI_ABORT_INTERNAL_FATAL_ERROR,	/*!< @brief  will be translated to META_ERROR_REASON_FATAL_INTERNAL_FAILURE */
	RHI_ABORT_INTERNAL_ERROR,		/*!< @brief  will be translated to META_ERROR_REASON_INTERNAL_FAILURE */
	RHI_ABORT_CANNOT_OPEN,			/* will be translated to META_FAIL_FATAL_CANNOT_OPEN_DEVICE status of the MetaAbortRecord call */
	RHI_ABORT_CANNOT_CLOSE,			/* will be translated to META_FAIL_FATAL_CANNOT_CLOSE_DEVICE status of the MetaAbortRecord call */
	RHI_ABORT_CANNOT_CONFIGURE,		/* will be translated to META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE status of the MetaAbortRecord, means that cannot configure the control device */
	RHI_ABORT_CANNOT_CHANGE,		/* will be translated to META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE status of the MetaAbortRecord, means that cannot change TPID filters or other device settings */
	RHI_ABORT_CANNOT_ATTACH,		/* will be translated to META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE status of the MetaAbortRecord, means that cannot attach RASP to the remux */
	RHI_ABORT_CANNOT_OWN,			/* will be translated to META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE status of the MetaAbortRecord, means that the MW couldn't grant ownership of the device to the RASP task*/
	RHI_ABORT_IO_ERROR,				/* will be translated to META_FAIL_FATAL_DEVICE_IO_ERROR status of the MetaAbortRecord call */
	RHI_OVERFLOW					/* will be translated to META_RASP_OVERFLOW status of the MetaAbortRecord call */
} RHI_STATUS;

typedef struct _RASP_ADDITIONAL_INFO_FOR_CALLBACK{
	XBOOL		bIsReorderingNeeded;	/*!< @brief If two rasp queues are being used then reordering is needed */
} RASP_ADDITIONAL_INFO_FOR_CALLBACK;

/*===========================================================================*/
/** @brief todo {ASYNC}
 *	  
 *    @param[in] connectionHandle	xConn handle if known
 *	  @param[in] raspHighConHandle	rasp high context handle
 *    @param[in] pRaspEvent
 *    @param[in] pPacketPayload
 *    @param[in] payloadLength
 *    @param[in] isLastEvent
 *
 */
/*===========================================================================*/
typedef void (*RHI_FN_NOTIFY_EVENT)	(XCONNECTION					connectionHandle,
									 RASP_HIGH_CONTEXT			    raspHighConHandle,
									 const COMMON_RASP_EVENT	   *pRaspEvent,
									 const XUCHAR		           *pPacketPayload,
									 unsigned int			        payloadLength,
									 XBOOL                          isLastEvent);

/*===========================================================================*/
/** @brief todo {ASYNC}
 *	  
 *    @param[in] connectionHandle	xConn handle if known
 *	  @param[in] raspHighConHandle	rasp high context handle
 *    @param[in] pRaspEvent
 *    @param[in] pPacketPayload
 *    @param[in] payloadLength
 *    @param[in] isLastEvent
 *
 */
/*===========================================================================*/
typedef void (*RHI_FN_NOTIFY_PAYLOAD_QUEUE_EVENT)	(XCONNECTION			connectionHandle,
									 RASP_HIGH_CONTEXT			    raspHighConHandle,
									 const RASP_PAYLOAD_QUEUE_EVENT	   *pRaspEvent,
									 XBOOL                          isLastEvent);

/*===========================================================================*/
/** @brief RHI callback function {ASYNC}
 *	  
 *	  @param[in] raspHighConHandle	rasp high context handle
 *    @param[in] notifyId
 *    @param[in] message {SIZENULL SIZECONST(UNDEFINED)}
 *
 */
/*===========================================================================*/
typedef void (*RHI_FN_NOTIFY_OTHER)	(XCONNECTION			connectionHandle,
									 RASP_HIGH_CONTEXT		raspHighConHandle,
									 RHI_NOTIFY_ID			notifyId,
									 RHI_STATUS				status,
									 const char			   *message,
									 void					*extraInfo);

typedef void (*RHI_FN_NOTIFY_DEBUG)	(RASP_HIGH_CONTEXT		raspHighConHandle,
									 RHI_DEBUG_ID			debugId,
									 const char			   *message);

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief This function is called, at system initialization time, to initialize the
 *  Component.
 *
 *  The function initializes module-level data and creates the RASP High Level Task.
 *
 *	Note: since it's called at Prepare time, Rasp devices and other components should not be called 
 *	from this function
 *
 *  @param[in]  maxBufferedEvents		# events that may be buffered, waiting for task
 *
 *  @param[in]	taskStackSize			stack size for Task
 *
 *  @param[in]	fnNotifyEvent			high level notification func for RASP Events
 *
 *  @param[in]	fnNotifyOther			high level notification func for miscellaneous
 *
 *  @return 	XSTATUS_OK if initialization successful, failure status if not
 *
 */
/*===========================================================================*/
XSTATUS RaspHighInit(unsigned int				maxBufferedEvents,
						 unsigned int				taskStackSize,
						 RHI_FN_NOTIFY_EVENT		fnNotifyEvent,
						 RHI_FN_NOTIFY_PAYLOAD_QUEUE_EVENT 	   fnNotifyPayloadQueueEvent,
						 RHI_FN_NOTIFY_OTHER		fnNotifyOther,
						 RHI_FN_NOTIFY_DEBUG        fnNotifyDebug);

/*===========================================================================*/
/** @brief This function is called, at system shut down time, to free the 
 *  Component's resources.
 *
 *  The function freeing module resources and destroy the RASP High Level Task.
 *
 *
 *  @return 	XSTATUS_OK if successful, failure status if not
 *
 */
/*===========================================================================*/
XSTATUS RaspHighShutdown(void);

/*===========================================================================*/
/** @brief This function is called, at system switch to Active level, to get the capabilities of the Rasp device.
 *
 *  The function returning the Capabilities from the Low Level Driver.
 *
 *
 *  @param[in]	pRaspCapabilities		-> buffer to return RASP Capabilities if wanted,
 *								        NULL if not
 *
 *	@param[out]	pRaspCapabilities		-> RASP Capabilities from Low Level Driver,
 *										if not NULL
 *
 *	@param[out]	pRaspPayloadQueueCapabilities	-> RASP Payload Queue Capabilities from Low Level Driver,
 *										if not NULL
 *
 *  @return 	XSTATUS_OK if initialization successful, failure status if not
 *
 */
/*===========================================================================*/
XSTATUS RaspHighEnableRasp	(COMMON_RASP_CAPS		   *pRaspCapabilities,
						COMMON_RASP_TP_PAYLOAD_QUEUE_CAPS	*pRaspPayloadQueueCapabilities);


/*===========================================================================*/
/** @brief Open a Rasp high context descriptor.
 *
 *
 *  @param[in]  connectionHandle	XConnection
 *
 *  @param[in]	raspHighConHandle	rasp high context handle
 *         
 *
 *  @return 	XSTATUS_OK if message sent, failure status if not
 *
 */
/*===========================================================================*/
XSTATUS RaspOpen (XCONNECTION			connectionHandle,
				  RASP_HIGH_CONTEXT		raspHighConHandle);

/*===========================================================================*/
/** @brief This function is called, by higher layer software, to prepare one of the RASP
 *  units in the STB.  It does this by sending a RASP_PREPARE_ID message to the
 *  task.
 *
 *  @param[in]  connectionHandle	XConnection
 *
 *  @param[in]  raspHighConHandle	rasp high context handle
 *
 *  @param[in]	eventMask			bit mask of PID-independent events to be filtered
 *
 *  @param[in]  eventType           the type of the requested event(s): rasp or indexer event
 *
 *  @param[in]  rspTsMode           
 *
 *
 *  @return 	XSTATUS_OK if message sent, failure status if not
 *
 */
/*===========================================================================*/
XSTATUS RaspPrepare	(XCONNECTION			connectionHandle,
					RASP_HIGH_CONTEXT		raspHighConHandle,
					XULONG					eventMask,
           			RASP_INDEXER_EVENT_TYPE eventType,
					RASP_TS_MODE			rspTsMode);

/*===========================================================================*/
/** @brief start a RASP
 *
 * This function is called, by higher layer software, to start one of the RASP
 * units in the STB.  It does this by sending a RASP_RUN_ID message to the
 * task.
 *
 *  @param[in]  connectionHandle	XConnection
 *
 *  @param[in]		raspHighConHandle	rasp high context handle
 *
 *
 *  @return 		XSTATUS_OK if message sent, failure status if not
 *
 */
/*===========================================================================*/
XSTATUS RaspRun	(	XCONNECTION			connectionHandle,
					RASP_HIGH_CONTEXT	raspHighConHandle);


/*===========================================================================*/
/** @brief stop a RASP
 *
 * This function is called, by higher layer software, to stop one of the RASP
 * units in the STB.  It does this by sending a RASP_STOP_ID message to the
 * task.
 *
 *  @param[in]  connectionHandle	XConnection
 *
 *  @param[in]  raspHighConHandle	rasp high context handle
 *
 *
 *  @return 	XSTATUS_OK if message sent, failure status if not
 *
 */
/*===========================================================================*/
XSTATUS RaspStop	(XCONNECTION			connectionHandle,
					RASP_HIGH_CONTEXT		raspHighConHandle);

/*===========================================================================*/
/** @brief free a RASP
 *
 * This function is called, by higher layer software, to free one of the RASP
 * units in the STB.  It does this by sending a RASP_FREE_ID message to the
 * task.
 *
 *  @param[in]  connectionHandle	XConnection
 *
 *  @param[in]  raspHighConHandle	rasp high context handle
 *
 *
 *  @return 	XSTATUS_OK if message sent, failure status if not
 *
 */
/*===========================================================================*/
XSTATUS RaspFree	(XCONNECTION			connectionHandle,
					RASP_HIGH_CONTEXT		raspHighConHandle);

/*===========================================================================*/
/** @brief Close a Rasp high context descriptor
 *
 *  @param[in]  connectionHandle	XConnection
 *
 *  @param[in]  raspHighConHandle	rasp high context handle
 *
 *
 *  @return 	XSTATUS_OK if message sent, failure status if not
 *
 */
/*===========================================================================*/
XSTATUS RaspClose (	XCONNECTION				connectionHandle,
					RASP_HIGH_CONTEXT		raspHighConHandle);

/*===========================================================================*/
/** @brief Request to get last Packet and Time (calling rasp device)
*
*  @param[in]  connectionHandle		XConnection
*
*  @param[in]  raspHighConHandle	rasp high context handle
*
*
*  @return 	XSTATUS_OK if message sent, failure status if not
*
*/
/*===========================================================================*/
XSTATUS RaspGetLastRaspPacketAndTime (	XCONNECTION				connectionHandle,
										RASP_HIGH_CONTEXT		raspHighConHandle);

/*===========================================================================*/
/** @brief Filter PID for specified event(s)
 *
 * This function is called, by higher layer software, to tell one of the RASPs
 * to start filtering an Elementary Stream PID for specified event(s).
 * The function sends a RASP_ADD_FILTER_ID message to the task, which performs
 * the actual work.
 *
 * Note that some platforms may not allow a PID filter to be set after the RASP
 * has been started.  For those platforms, this function should not be called
 * after RaspStart for a given recording.
 *
 *  @param[in]	connectionHandle	 XConnection
 *  @param[in]  raspHighConHandle	rasp high context handle
 *  @param[in]  esPid				the Elementary Stream PID
 *  @param[in]	eventMask			bit mask of PID-independent events to be filtered
 *									EVENT_MASK_PAYLOAD set to return payload with event
 *  @param[in]  eventType           the type of the requested event(s): rasp or indexer event        
 *
 *  @return 	XSTATUS_OK if message sent, failure status if not
 *
 */
/*===========================================================================*/
XSTATUS RaspAddPidFilter (	XCONNECTION					connectionHandle,
							RASP_HIGH_CONTEXT			raspHighConHandle,
							XULONG						esPid,
							XULONG						eventMask,
							RASP_INDEXER_EVENT_TYPE		eventType);


/*===========================================================================*/
/** @brief Filter PID for specified Payload event(s)
 *
 * This function is called, by higher layer software, to tell one of the RASPs
 * to start filtering an Elementary Stream PID for specified Payload event(s).
 * The function sends a RASP_ADD_TP_PAYLOAD_FILTER_ID message to the task, which performs
 * the actual work.
 *
 * Note that some platforms may not allow a PID filter to be set after the RASP
 * has been started.  For those platforms, this function should not be called
 * after RaspStart for a given recording.
 *
 *  @param[in]	connectionHandle	 XConnection
 *  @param[in]  raspHighConHandle	rasp high context handle
 *  @param[in]  esPid				the Elementary Stream PID
 *  @param[in]  pesEventMask		bit mask of PID-independent events to be filtered along with the PES events
 *  @param[in]  esEventMask           	bit mask of the ES events to be filtered      
 *
 *  @return 	XSTATUS_OK if message sent, failure status if not
 *
 */
/*===========================================================================*/
XSTATUS RaspAddTpPayloadPidFilter (	XCONNECTION			connectionHandle,
									RASP_HIGH_CONTEXT	raspHighConHandle,
									XULONG				esPid,
									XULONG				pesEventMask,
									XULONG				esEventMask);


/*===========================================================================*/
/** @brief Remove filter for specified event(s)
 *
 * This function is called, by higher layer software, to tell one of the RASPs
 * to stop filtering an Elementary Stream PID for specified event(s).
 *
 * The functionality is not yet implemented; if called, we only return an error
 * status, without printing a message, because we're not sure how much it matters
 * to the caller.
 *
 *  @param[in]	connectionHandle	 XConnection
 *
 *  @param[in]  raspHighConHandle	rasp high context handle
 *
 *  @param[in]  esPid				the Elementary Stream PID
 *
 *  @param[in]	eventMask			bit mask of PID-independent events to be filtered
 *
 *  @param[in]  eventType           the type of the requested event(s): rasp or indexer event        
 *
 *  @return 	XSTATUS_OK if message sent, failure status if not
 *
 */
/*===========================================================================*/
XSTATUS RaspRemovePidFilter	(	XCONNECTION					connectionHandle,
								RASP_HIGH_CONTEXT			raspHighConHandle,
								XULONG						esPid,
								XULONG						eventMask,
								RASP_INDEXER_EVENT_TYPE		eventType);

/*===========================================================================*/
/** @brief Remove filter for specified Payload event(s)
 *
 * This function is called, by higher layer software, to tell one of the RASPs
 * to stop filtering an Elementary Stream PID for specified Payload event(s).
 *
 * The functionality is not yet implemented; if called, we only return an error
 * status, without printing a message, because we're not sure how much it matters
 * to the caller.
 *
 *  @param[in]	connectionHandle	 XConnection
 *
 *  @param[in]  raspHighConHandle	rasp high context handle
 *
 *  @param[in]  esPid				the Elementary Stream PID
 *
 *  @param[in]  pesEventMask		bit mask of PID-independent events and PES events to be filtered
 *
 *  @param[in]  esEventMask           	bit mask of ES events to be filtered       
 *
 *  @return 	XSTATUS_OK if message sent, failure status if not
 *
 */
/*===========================================================================*/
XSTATUS RaspRemoveTpPayloadPidFilter (	XCONNECTION					connectionHandle,
										RASP_HIGH_CONTEXT			raspHighConHandle,
						 				XULONG						esPid,
										XULONG					   	pesEventMask,
										XULONG					   	esEventMask);

/*===========================================================================*/
/** @brief Requests to get Rasp handle of existing Rasp context with rasp id same as rasp id of given XCONNECTION  *
 *
 * The function sends a RASP_LOCK_EXISTING_RASP_HANDLE_ID message to the task, which performs
 * the actual work and returns the RASP_HIGH_CONTEXT

 *
 *  @param[in]  	connectionHandle			XConnection
 *   
 *
 *  @return 	XSTATUS_OK if message sent, failure status if not
 *
 */
/*===========================================================================*/
XSTATUS RaspGetLockExistingRaspHandleWithSameRasp(XCONNECTION			connectionHandle);


/*===========================================================================*/
/** @brief print information about the RASP High Level Component
 *
 * This function shows the current status of the Component.  It does this by
 * sending a message to the task, which calls printStat to print the status.
 *
 *  @param[in]  raspHighConHandle	rasp high context handle	
 *
 *  @param[in]	fullStat            if True, print full report else summary     
 *
 *  @return 	XSTATUS_OK if message sent, failure status if not
 *
 */
/*===========================================================================*/
XSTATUS RaspHighStat	(RASP_HIGH_CONTEXT		raspHighConHandle,
						 int					fullStat);

 
/** @} 
    * End of group belonging
    */

#endif

