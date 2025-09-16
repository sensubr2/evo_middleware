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
#include "meta_mst.h"

/******************** TYPE DEFINITIONS ****************************************/

/** @defgroup structs Structs
 *
 * @{
 */

typedef struct _META_RASP_EVENT
{
	META_PACKET_NUM			packetNumber;    /* !< @brief  number of packet where the event take place */
	META_TIME				eventTime;			 /* !< @brief */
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
	META_TIME				eventTime;			 /* !< @brief */
	XULONG					pesEventDescriptor; /* !< @brief */
	XULONG					esEventDescriptor; /* !< @brief */
	META_PID				pid;			 /* !< @brief */
	META_PTS	   			pts;  /* !< @brief the size is payloadLength {SIZEPARAM(payloadLength) SIZECONT(188)}*/
	XUCHAR					picType;	 /* !< @brief */   
} META_RASP_PAYLOAD_QUEUE_EVENT;



/** @} 
    * End of group belonging
    */

/*===========================================================================*/
/** @brief TODO {ASYNC} Notification for event on TP Header QUEUE
 *
 *   @param[in]   contextHandle TODO
 *
 *   @param[todo] contextHandle TODO
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *   
 *
 */
/*===========================================================================*/
typedef int (*META_FN_RASP_EVENT_NOT)	(META_CONTEXT				contextHandle,
										 const META_RASP_EVENT	   *pMetaRaspEvent);

/*===========================================================================*/
/** @brief TODO {ASYNC} Notification for event on TP Payload QUEUE
 *
 *   @param[in]   contextHandle TODO
 *
 *   @param[todo] contextHandle TODO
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
/** @brief TODO {ASYNC} Notification for last Unreported PTS
*
*   @param[in]   contextHandle TODO
*
*   @param[todo] contextHandle TODO
*
*   @return META_SUCCESS if successful, failure status otherwise
*   
*
*/
/*===========================================================================*/
typedef int (*META_FN_LAST_UNREPORTED_PTS_NOTIFY)	(
							META_CONTEXT			contextHandle,
							META_PTS				*pLastUnreportedPts);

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
META_STATUS MetaRaspInit	(unsigned int		maxBufferedEvents);

/*===========================================================================*/
/** @brief  release resources at shut down
 *
 *
 *   @return META_SUCCESS 
 *
 */
/*===========================================================================*/
META_STATUS MetaRaspShutdown(void);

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
META_STATUS MetaRaspSecondInit	(void);

/*===========================================================================*/
/** @brief Metadata-Rasp interface finishing initialization 
 *
 *   This function is called at switch to Active state, to finish all necessary
 *   initialization for this (MDI) module.
 * 	
 * 	 This function prepares the usage Rasp device by MDI by calling CDI among others.
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaRaspEnableRasp	(void);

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
 *			                        to be acquired.
 *
 *  @param[in,out]	pRaspHighConHandle	The Rasp high context Handle. 
 *					Can be an in parameter in case of RASP sharing where RASP context
 *					should not be allocated.
 *
 *  @return		META_SUCCESS if successful, otherwise it returns
 *				the specific failure.
 *
 */
/*===========================================================================*/
META_STATUS MetaRaspGetRaspHighConHandle (XCONNECTION			connectionHandle,
										  META_CONTEXT			masterConHandle,
										  RASP_HIGH_CONTEXT    *pRaspHighConHandle);

/*===========================================================================*/
/** @brief Release the rasp high context handle
 *
 *  Each module which called to MetaRaspGetRaspHighConHandle has to call to the current 
 *	function (the same number of times) when it doesn't need the rasp high context
 *	handle anymore. The function decrements the variable raspHighConHandleCount
 *	and when this former arrives to 0, calls the rasp high to close the descriptor 
 *	of this recording and set the context descriptor of meta_rsp.
 *
 *  @param[in]	raspHighConHandle  The rasp high context handle to release.
 *  @param[in]	masterConHandle    The master context (required because of RASP sharing)
 *
 *  @return		META_SUCCESS if successful, otherwise it returns
 *				the specific failure.
 *
 */
/*===========================================================================*/
META_STATUS MetaRaspRelRaspHighConHandle (RASP_HIGH_CONTEXT    raspHighConHandle,
										  META_CONTEXT		   masterConHandle);

/*===========================================================================*/
/** @brief Get the last time and packet received from the RASP
 *
 * The return time and packet do NOT Take into consideration append.
 * If no RASP events were received yet, invalidUi64 will be returned.
 *
 * INPUTS
 *
 *  @param[in]	masterConHandle    context handle of a recording
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful
 *							failure status otherwise
 *		pLastRaspEventTime	time META_SUCCESS
 *		pLastRaspEventPkt	packet number if META_SUCCESS
 *
 */
/*===========================================================================*/
META_STATUS MetaRspGetLastRaspEvent (META_CONTEXT		masterConHandle,
									 META_TIME		   *pLastRaspEventTime,
									 META_PACKET_NUM   *pLastRaspEventPkt);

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

#ifdef META_RASP_SHARING
/*===========================================================================*/
/** @brief	Coordinates the first packet available for beginning of recording
 *
 *	@param[in] contextHandle	Handle of the Context
 *	@param[in] pSuggestedPacket	Smallest packet can that can be used
 *	@param[in] pktInterval		Packet interval for skips from pSuggestedPacket if pSuggestedPacket can't be used
 *	@param[out] pFinalPacket	Packet number that should be used for beginning of recording
 *
 *	@return				META_SUCCESS if successful  
 *						failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaRspCoordinateFirstAvailablePacket (
								META_CONTEXT 	   	masterConHandle,
								META_PACKET_NUM	   	*pSuggestedPacket,
								XULONG 				pktInterval,
								META_PACKET_NUM 	*pFinalPacket);

#endif

#ifdef META_RASP_SHARING
/*===========================================================================*/
/** @brief	Request to stop the recording at the current Rasp offset (the rasp device is 
*			NOT stopped) and return this value to MS. We assume the current rasp offset
* 			is >= to written stream file offset. After getting the current last rasp event
*			from rasp, ignore all the rest of events until "real stop" arrives.
*	!!	Relevant only for Rasp Sharing feature	!!
*
*	@param[in] contextHandle		Handle of the Context
*	@param[in] fnStopPacketNotify	Callback function to be called with last
*									offset of the recording
*
*	@return				META_SUCCESS if successful  
*						failure status otherwise
*
*/
/*===========================================================================*/
META_STATUS MetaRspStopRecAtLastRaspEvent (
								META_CONTEXT				masterConHandle,
								META_FN_STOP_PACKET_NOTIFY	fnStopPacketNotify);
#endif

#ifndef META_NON_DEBUG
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
#endif

/** @} 
    * End of group belonging
    */
