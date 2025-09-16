/*===========================================================================*/ 
/** @mainpage  Meta_rsp.h -- XTV Services (Metadata) RASP Interface include file
 * 
 * This file contains all definitions for the interface between XTV Services
 * (Metadata) and the RASP software.
 *
 * Copyright (C) 2001 NDS.  All rights reserved.
 *
 * @author Eric Goldstein
 *
 * @date 16-03-04
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/

#include "rasp_hil.h"	/* RASP Low Level definitions for META_RASP_EVENT */

/******************** TYPE DEFINITIONS ****************************************/

/** @defgroup structs Structs
 *
 * @{
 */

typedef struct _META_RASP_EVENT
{
	META_PACKET_NUM			packetNumber;    /* !< @brief  number of packet where the event take place */
	META_TIME				time;			 /* !< @brief */
	COMMON_F_RASP_EV_MASK	eventDescriptor; /* !< @brief */
	META_PID				pid;			 /* !< @brief */
	XULONG					pcr32;			 /* !< @brief  event time in pcr unit */ 
	const XUCHAR		   *pPacketPayload;  /* !< @brief the size is payloadLength {SIZEPARAM(payloadLength) SIZECONT(188)}*/
	unsigned int			payloadLength;	 /* !< @brief */   
	RASP_INDEXER_EVENT_TYPE event_type;		 /* !< @brief */ 
} META_RASP_EVENT;

typedef struct _META_RASP_PAYLOAD_QUEUE_EVENT
{
	META_PACKET_NUM			packetNumber;    /* !< @brief  number of packet where the event take place */
	META_TIME				time;			 /* !< @brief */
	XULONG					pesEventDescriptor; /* !< @brief */
	XULONG					esEventDescriptor; /* !< @brief */
	META_PID				pid;			 /* !< @brief */
	META_PTS	   			pts;  /* !< @brief the size is payloadLength {SIZEPARAM(payloadLength) SIZECONT(188)}*/
	XUCHAR					picType;	 /* !< @brief */   
} META_RASP_PAYLOAD_QUEUE_EVENT;

typedef struct _META_PERIODICAL_TIME
{
	META_PACKET_NUM			packetNumber;
	META_TIME				time;			 
} META_PERIODICAL_TIME;

/** @} 
    * End of group belonging
    */

/*===========================================================================*/
/** @brief {ASYNC} Notification for event on TP Header QUEUE
 *
 *   @param[in]		contextHandle 
 *
 *   @param[in]		pMetaRaspEvent
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *   
 *
 */
/*===========================================================================*/
typedef int (*META_FN_RASP_EVENT_NOT)	(META_CONTEXT				contextHandle,
										 const META_RASP_EVENT	   *pMetaRaspEvent);

/*===========================================================================*/
/** @brief {ASYNC} Notification for event on TP Payload QUEUE
*
*   @param[in]		contextHandle 
*
*   @param[in]		pMetaRaspPayloadQueueEvent 
*
*   @return META_SUCCESS if successful, failure status otherwise
*   
*
*/
/*===========================================================================*/
typedef int (*META_FN_RASP_PAYLOAD_QUEUE_EVENT_NOT)	(
							META_CONTEXT							contextHandle,
							const META_RASP_PAYLOAD_QUEUE_EVENT	    *pMetaRaspPayloadQueueEvent);

/*===========================================================================*/
/** @brief {ASYNC} Notification for last Unreported PTS
*
*   @param[in]		contextHandle 
*
*   @param[out]		pLastUnreportedPts 
*
*   @return META_SUCCESS if successful, failure status otherwise
*   
*
*/
/*===========================================================================*/
typedef int (*META_FN_LAST_UNREPORTED_PTS_NOTIFY)	(
							META_CONTEXT			contextHandle,
							META_PTS				*pLastUnreportedPts);

/*===========================================================================*/
/** @brief {ASYNC} Notification for periodical time
*
*   @param[in]		contextHandle 
*
*   @param[in]		pMetaPeriodicalTime 
*
*   @return META_SUCCESS if successful, failure status otherwise
*   
*
*/
/*===========================================================================*/
typedef int (*META_FN_PERIODICAL_TIME_NOTIFY)	(META_CONTEXT					contextHandle,
												 const META_PERIODICAL_TIME		*pMetaPeriodicalTime);

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief Metadata-Rasp interface initialization
 *
 *   This function is called at initialization time, to perform all necessary
 *   initialization for this module.
 *
 *   @param[in] maxBufferedEvents		events that may be buffered at RASP High Level
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaRaspInit	(unsigned int				maxBufferedEvents);

/*===========================================================================*/
/** @brief Register Event notification function
 *
 *   This function is called at initialization time, to save a pointer to a
 *   Event Notification Function, which is called when an event is received from
 *   the RASP High Level Component.
 *
 *   Up to MAX_EVENT_NOTIFY_FUNCS functions may be registered for notification.
 *
 *   @param[in] fnEventNotify			Event notification function
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaRaspRegEventNotify	(META_FN_RASP_EVENT_NOT		fnEventNotify);

/*===========================================================================*/
/** @brief Register Payload Event notification function
*
*   This function is called at initialization time, to save a pointer to a
*   Payload Event Notification Function, which is called when a Payload event is received from
*   the RASP High Level Component.
*
*   Up to MAX_EVENT_NOTIFY_FUNCS functions may be registered for notification.
*
*   @param[in] fnPayloadEventNotify			Event notification function
*
*   @return META_SUCCESS if successful, failure status otherwise
*
*/
/*===========================================================================*/
META_STATUS MetaRaspRegPayloadQueueEventNotify	(META_FN_RASP_PAYLOAD_QUEUE_EVENT_NOT		fnPayloadEventNotify);

/*===========================================================================*/
/** @brief Register last unreported pts notification function
*
*   This function is called at initialization time, to save a pointer to a
*   Last Unreported PTS Notification Function, which is called when a 
*	recording is stopped and before saving the last time and packet
*
*   Up to MAX_EVENT_NOTIFY_FUNCS functions may be registered for notification.
*
*   @param[in] fnPayloadEventNotify			Event notification function
*
*   @return META_SUCCESS if successful, failure status otherwise
*
*/
/*===========================================================================*/
META_STATUS MetaRaspRegLastUnreportedPtsNotify	(META_FN_LAST_UNREPORTED_PTS_NOTIFY			fnLastUnreportedPtsNotify);

/*===========================================================================*/
/** @brief Register periodical time notification function
*
*   This function is called at initialization time, to save a pointer to an
*   Event Notification Function, which is called when the requested RASP time has passed.
*
*   Up to MAX_EVENT_NOTIFY_FUNCS functions may be registered for notification.
*
*   @param[in] fnPeriodicalTimeNotify			Periodical Time notification function
*   @param[in] requestedTime					the time interval of the notifications
*
*   @return META_SUCCESS if successful, failure status otherwise
*
*/
/*===========================================================================*/
META_STATUS MetaRaspRegPeriodicalTimeNotify	(META_FN_PERIODICAL_TIME_NOTIFY		fnPeriodicalTimeNotify,
											 XULONG								requestedTime);

/*===========================================================================*/
/** @brief Returns the Rasp High context handle.
 *
 * For each call to XTT036 (API between MDI and Rasp High) a Rasp High context
 * handle is necessary. And so each module in the MDI needs to call the current
 * function before calling an XTT036 function, in order to get the handle.
 * Furthermore, the first time this function is called during a specific recording
 * a new descriptor is allocated in meta_rsp and each call to this function increments
 * the raspHighConHandleCount variable. 
 *
 *  @param[in]	connectionHandle    The XConnection
 *  @param[in]   masterConHandle		The MDI context handle
 *  @param[in]   needStartStopSem    Boolean which says if the Start/stop semaphore need
 *			                        to be acquired.
 *
 *  @param[out]	pRaspHighConHandle	The Rasp high context Handle.
 *
 *  @return		META_SUCCESS if successful, otherwise it returns
 *				the specific failure.
 *
 */
/*===========================================================================*/
META_STATUS MetaRaspGetRaspHighConHandle (XCONNECTION			connectionHandle,
										  META_CONTEXT			masterConHandle,
										  XBOOL                 needStartStopSem,
										  RASP_HIGH_CONTEXT    *pRaspHighConHandle);

/*===========================================================================*/
/** @brief Attach to an existing rasp high handle
 *
 * Incrementing the attachRaspHighCon of a given descriptor, according to its
 * Rasp High context handle.
 *
 *  @param[in]	raspHighConHandle	The rasp high context handle
 *  @param[in]  bNeedStartStopSem   Boolean which says if the 
 *									Start/stop semaphore need
 *			                        to be acquired.
 *
 *  @return		META_SUCCESS if successful, otherwise it returns
 *				the specific failure.
 *
 */
/*===========================================================================*/
META_STATUS MetaAttachRaspHighConHandle (RASP_HIGH_CONTEXT     raspHighConHandle,
										 XBOOL                 bNeedStartStopSem);

/*===========================================================================*/
/** @brief Release the rasp high context handle
 *
 *  Each module which called to MetaRaspGetRaspHighConHandle has to call to the current 
 *	function (the same number of times) when it doesn't need the rasp high context
 *	handle anymore. The function decrements the variable raspHighConHandleCount
 *	and when this former arrives to 0, calls the rasp high to close the descriptor 
 *	of this recording and set the context descriptor of meta_rsp.
 *
 *  @param[in]	raspHighConHandle    The rasp high context handle to release.
 *
 *  @return		META_SUCCESS if successful, otherwise it returns
 *				the specific failure.
 *
 */
/*===========================================================================*/
META_STATUS MetaRaspRelRaspHighConHandle (RASP_HIGH_CONTEXT    raspHighConHandle);

/*===========================================================================*/
/** @brief Returns the packet number and time of the last Rasp event
 *
 *   @param[in]	masterConHandle		Master Context number
 *
 *   @param[out] pLastRaspEventTime  time of the last Rasp event
 *   @param[out] pLastRaspEventPkt   packet number of the last Rasp event
 *
 *   @return	META_SUCCESS if successful, otherwise it returns
 *				the specific failure.
 *
 */
/*===========================================================================*/
META_STATUS MetaRaspGetLastEventTimePkt(META_CONTEXT		masterConHandle,
										META_TIME		   *pLastRaspEventTime,
										META_PACKET_NUM	   *pLastRaspEventPkt);

/*===========================================================================*/
/** @brief Get if mpeg2 i frame indexing is supported 
 *
 * This checks according to the RASP capabilities if mpeg2 iframe indexing is supported
 *
 * INPUTS
 *
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful
 *							failure status otherwise
 *		pBIframeIndexingSupported	whether or not it is supported
 *
 */
/*===========================================================================*/
META_STATUS MetaRspIsIframeIndexingSupported(XBOOL *pBIframeIndexingSupported);

/*===========================================================================*/
/** @brief Get if pts indexing is supported 
 *
 * This checks according to the RASP capabilities if pts indexing is supported
 *
 * INPUTS
 *
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful
 *							failure status otherwise
 *		pBPtsIndexingSupported	whether or not it is supported
 *
 */
/*===========================================================================*/
META_STATUS MetaRspIsPtsIndexingSupported(XBOOL *pBPtsIndexingSupported);

/*===========================================================================*/
/** @brief Get if tick events from the rasp are supported 
 *
 * This checks according to the RASP capabilities if tick events is supported
 *
 * INPUTS
 *
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful
 *							failure status otherwise
 *		pBTickEventSupported	whether or not it is supported
 *
 */
/*===========================================================================*/
META_STATUS MetaRspIsTickEventSupported(XBOOL *pBTickEventSupported);

/*===========================================================================*/
/** @brief Set a variable's value to a Rasp invalid value
*
*   This function sets a variable's value to a Rasp invalid 64 bit value.
*
*	 @param[in]  varToSet		64 bit variable to set				
*
*   @return META_SUCCESS
*
*/
/*===========================================================================*/
META_STATUS MetaRaspSetRaspInvalidPktNum (XI64 *varToSet);

/*===========================================================================*/
/** @brief Tests whether a variable's value is set
*         to a Rasp invalid value
*
*	This function tests whether a 64 bit variable's value is set to a Rasp 
*	invalid value
*
*	 @param[in]  varToSet		64 bit variable to set				
*
*   @return XTRUE if value is invalid
*   @return XFALSE if value is not invalid
*/
/*===========================================================================*/
XBOOL MetaRaspTestRaspInvalidPktNum	(XI64 *varToTest);

/*===========================================================================*/
/** @brief Enables/disables ES_PES_INDEXING feature
 *	If bSetEsPesIndexingMode == XTRUE sets the ES_PES_INDEXING to eanbled
 *	If bSetEsPesIndexingMode == XFALSE sets the ES_PES_INDEXING to disabled
 * 	In case is set to XTRUE while not supported by RASP, returns an error
 * 
 *  Called by FOSH
 *  Shouldn't be called while active recording exists
 *
 * @param[in] bSetEsPesIndexingMode		desired mode of the PES_INDEXING
 *
 *
 *  @return	META_SUCCESS if successful, failure status otherwise
 *			if META_FAILURE is returned -no change will take place
 */
/*===========================================================================*/
META_STATUS MetaRaspSetEsPesIndexingMode  (XBOOL              bSetEsPesIndexingMode);

/*===========================================================================*/
/** @brief Print information about a context
 *
 *   This function shows the current status of a context.
 *
 *   @param[in]	masterConHandle		Master Context number
 *
 *   @param[in] fullStat            indicates how much status info to print
 *
 *   @return META_SUCCESS 
 *
 */
/*===========================================================================*/
META_STATUS MetaRaspStat	(META_CONTEXT		masterConHandle,
							 int				fullStat);
 
/** @} 
    * End of group belonging
    */
