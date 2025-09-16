/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef META_EXT_RASP_H_
#define META_EXT_RASP_H_

#include "xtvtypes.h" /* for XCONNECTION */
#include "meta_def.h"


/**
* @addtogroup META_EXT_RASP
*
* @{
*/

#define META_EXT_RASP_MAX_RASP_HANDLES  (2)   /*!< @brief The maximum number of rasp handles per xocn handle */

#define META_EXT_RASP_MAX_PIDS  (16)   /*!< @brief The maximum number of pids per xcon handle */

#define META_EXT_RASP_INVALID_RASP_HANDLE	((XULONG)0x00000000)	/*!< @brief Invalid RASP handle */

#define META_EXT_RASP_INVALID_PID			0xFFFF /*!< @brief Invalid RASP PID */

/* TBD: this value is correct for BDL project. need to advise regarding other projects */
#define META_EXT_RASP_MAX_CONTEXTS  (4)  /*!< @brief  META_EXT_RASP max context */

/* @brief RASP event types for DVB and DSS */
#define META_EXT_RASP_PAYLOAD_UNIT_START_INDICATOR		0x00000001 /*!< @brief PUSI bit event */
#define META_EXT_RASP_CHANGES_ES_TO_NOT_SCRAMBLED		0x00000002 /*!< @brief Clear event */
#define META_EXT_RASP_CHANGES_ES_TO_EVEN_SCRAMBLED		0x00000004 /*!< @brief Even polarity event */
#define META_EXT_RASP_CHANGES_ES_TO_ODD_SCRAMBLED		0x00000008 /*!< @brief Odd polarity event */
#define META_EXT_RASP_DISCONTINUITY_INDICATOR			0x00000100 /*!< @brief Discontinuity event */
#define META_EXT_RASP_RANDOM_ACCESS_INDICATOR			0x00000200 /*!< @brief Random Access Indicator bit event */
#define META_EXT_RASP_ES_PRIORITY_INDICATOR				0x00000400 /*!< @brief ES Priority indicator event */
#define META_EXT_RASP_PCR_FLAG							0x00000800 /*!< @brief PCR event */
#define META_EXT_RASP_OPCR_FLAG							0x00001000 /*!< @brief OPCR event */
#define META_EXT_RASP_SPLICING_POINT_FLAG				0x00002000 /*!< @brief Splicing point event */
#define META_EXT_RASP_TRANSPORT_PRIVATE_DATA_FLAG		0x00004000 /*!< @brief Private data event */
#define META_EXT_RASP_ADAPTATION_FIELD_EXTENSION_FLAG	0x00008000 /*!< @brief Adaptation field event */


#define META_EXT_RASP_BUNDLE_BOUNDARY					0x00000001 /*!< @brief BB bit event */
#define META_EXT_RASP_TIME_CODE							0x00000400 /*!< @brief Time code event */
#define META_EXT_RASP_RTS								0x00000800 /*!< @brief RTS event */
#define META_EXT_RASP_AUX								0x00001000 /*!< @brief Auxiliary packet event */
#define META_EXT_RASP_MODIFIABLE						0x00002000 /*!< @brief Modifiable event */
#define META_EXT_RASP_CURRENT_FIELD						0x00004000 /*!< @brief Current field event */



/** @brief META_INDEXER_RaspEvent Defines RASP events */
typedef XULONG META_EXT_RASP_EVENT;

/** @brief META_EXT_RASP_PID */
typedef XUSHORT META_EXT_RASP_PID;

/** @brief META_EXT_RASP_HANDLE */
typedef XULONG META_EXT_RASP_HANDLE;

/** @brief META_EXT_RASP_USER_COOKIE User Context parameter (aka user cookie) */
typedef XULONG META_EXT_RASP_USER_COOKIE;

/** @brief META_EXT_RASP_EVENT_TYPE RASP events type */
typedef enum META_EXT_RASP_EVENT_TYPE_TAG
{
	META_EXT_RASP_EVENT_TYPE_INVALID  = 0,
	META_EXT_RASP_EVENT_TYPE_RASP,
	META_EXT_RASP_EVENT_TYPE_LAST
} META_EXT_RASP_EVENT_TYPE;


/* @brief return status for META_INDEXER. All the listed errors below are unrecoverable errors */

enum
{
	META_STATUS_EXP_RASP_BASE = 0x300,
	META_MAX_RASP_HANDLES_EXCEEDED,	
	META_INVALID_RASP_HANDLE,			
	META_MAX_PIDS_EXCEEDED,		
	META_INVALID_RASP_TYPE
};

/** @brief META_INDEXER_RaspEvent Defines RASP event data */
typedef struct META_EXT_RASP_EVENT_INFO_TAG
{
	XI64					packetNumber;			/*!< @brief packet number which the event occured */
	XI64					time;					/*!< @brief RASP clock when the event occured */
	META_EXT_RASP_EVENT		raspEventDescriptor;	/*!< @brief RASP events */
	META_EXT_RASP_PID		pid;					/*!< @brief PID of the packet number which the event occured */
	XULONG					pcr32;					/*!< @brief PCR clock when the event occured */
	const XUCHAR			*pPacketPayload;		/*!< @brief the packet payload of the packect which the event occured 
													{SIZEPARAM(payloadLength) SIZECONST(UNDEFINED)}*/
	XUSHORT					payloadLength;			/*!< @brief the length of the packet which the event occured */
} META_EXT_RASP_EVENT_INFO;

/** @brief META_EXT_RASP_EVENT_CONF Defines RASP pid configuration */
typedef struct _META_EXT_RASP_EVENT_CONF
{
	META_EXT_RASP_PID			pid;			/*!< @brief PID which the event occurred */
	META_EXT_RASP_EVENT_TYPE	raspEventType;	/*!< @brief event type */
	META_EXT_RASP_EVENT			raspEventMask;	/*!< @brief event mask */
	META_EXT_RASP_EVENT			payloadMask;	/*!< @brief payload mask */
}META_EXT_RASP_EVENT_CONF;

/*===========================================================================*/
/**  @brief A client supplied callback function that notifies the client 
*  about new events that were detected in the stream associate with the 
*  XConnections. 
*
*  The function is registered via the META_EXT_RASP_EVENT_RegisterEventListener()
*  method. {ASYNC}
*
*  @param[in] raspHandle A unique handle to this session
*  @param[in] raspEvent_type Type of RASP event
*  @param[in] raspEvent_info New RASP events infor detected in the stream.
*  @param[in] cookie cookie The cookie sent with the call to 
*	 META_EXT_RASP_RegisterRaspEventListener
*
*  @retval void
*
*  @sa META_EXT_RASP_EVENT_RegisterEventListener()
*===========================================================================*/
typedef void (*META_EXT_RASP_EVENT_LISTENER)(META_EXT_RASP_HANDLE			raspHandle,
											 META_EXT_RASP_EVENT_TYPE		raspEventType,
											 META_EXT_RASP_EVENT_INFO		raspEventInfo,
											 META_EXT_RASP_USER_COOKIE	cookie);

/*===========================================================================*/
/**  @brief A client supplied callback function that notifies the client that
*  record was stopped and that the RASP was closed.
*
*	 No more events will be sent for this rasp handle after this function is
*  called. 
*  The listeners will be removed for this connection and
*  rasp handle for this session will not be valid anymore {ASYNC}
*  
*  @param[in] raspHandle		A unique handle to this session
*  @param[in] cookie			cookie The cookie sent with the call to 
*	 META_EXT_RASP_RegisterRaspEventListener
*
*  @retval void
*
*===========================================================================*/

typedef void (*META_EXT_RASP_FREE_LISTENER)(META_EXT_RASP_HANDLE		raspHandle,
											META_EXT_RASP_USER_COOKIE	cookie);

/*===========================================================================*/
/**  @brief A client supplied callback function that notifies the client 
*  to register to the rasp at the beginning of the recording 
*
*  The function is registered via the META_EXT_RASP_RegisterConfigListener()
*  method. {ASYNC}
*
*  @param[in]	xconHandle			record xconnection
*  @param[in]	raspHandle			rasp handle 
*  @param[in]	recordInitialPkt	the packet number of the append point
*  @param[in]	recordInitialTime	the time of the append point
*  @param[in]	maxPidsArraySize	the maximum number of rasp event that can be configured
*
*  @param[out]	aRequestedRaspEvents	array of the rasp pid
*  @param[out]	pActualPidsArraySize	the number of pids in the array. If the
*					client is not interested to register to this record, this value 
*					should set to 0.
*  @param[out]	pRaspEventListener		a callback that will be called when the
*					requested				event occurred
*  @param[out]	pRaspFreeListener		[optional] a callback that will be called when
*					the rasp is freed
*  @param[out]	pCookie					a cookie that will be sent with both 
*											of the above callbacks
*
*  @retval	META_SUCCESS If successful
*				META_FAILURE otherwise
*
*===========================================================================*/
typedef META_STATUS (*META_EXT_RASP_CONFIG_LISTENER)(
	/* in parameters */
	XCONNECTION							xconHandle,
	META_EXT_RASP_HANDLE				raspHandle,
	META_PACKET_NUM						recordInitialPkt,
	META_TIME                           recordInitialTime,
	XULONG								maxPidsArraySize,
	/* out parameters */
	META_EXT_RASP_EVENT_CONF			*aRequestedRaspEvents,
	XULONG								*pActualPidsArraySize,
	META_EXT_RASP_EVENT_LISTENER		*pRaspEventListener,
	META_EXT_RASP_FREE_LISTENER			*pRaspFreeListener, 
	META_EXT_RASP_USER_COOKIE			*pCookie);

/*===========================================================================*/
/**   @brief Initialises the META_EXT_RASP interface

@retval    META_SUCCESS If successful,
META_FAILURE otherwise 	  
*/
META_STATUS META_EXT_RASP_Init (void);		

/*===========================================================================*/
/**   @brief Terminates the META_EXT_RASP interface

Terminates the interface and free all resources

@retval    META_SUCCESS If successful
META_FAILURE otherwise 
*/
META_STATUS META_EXT_RASP_Terminate (void);

/*===========================================================================*/
/**  @brief Allows META_EXT_RASP clients to register listeners that will be called
*			during start record and will have the opportunity to add rasp filters
*			and to register callback functions (META_EXT_RASP_EVENT_LISTENER,
*			META_EXT_RASP_FREE_LISTENER)
*			
*			The registration to this function is done during init
*			
*  @param[in] configListener a callback function that will be called in start record
*
*  @retval	META_SUCCESS	If successful
*  @retval	META_FAILURE	Otherwise
*/
META_STATUS META_EXT_RASP_RegisterConfigListener(
	META_EXT_RASP_CONFIG_LISTENER     configListener);

/*===========================================================================*/
/**  @brief Allows META_EXT_RASP clients to register listeners with META for RASP 
*  events and RASP close
*
*  The MDI will notify the event listener when new event was detected in the
*  stream and the free listener when the RASP is closed.
*  The listeners will be removed for this connection and rasp handle for this
*  session will not be valid any more once META_EXT_RASP_FREE_LISTENER is called
*  if it wasn't already un-registered. 
*  
*  This function should be called only if the RASP allows configuration during
*  run time, otherwise, META_EXT_RASP_RegisterConfigListener should be called
*
*  @param[in] xconHandle The XCONNECTION handle of the recording. The listeners will
*				be activated on this xconnection handle
*  @param[in] raspEvent_listener The listener to be called for each 
*				requested RASP event
*  @param[in] raspFreeListener The listener to be called when RASP is
*				closed.
*  @param[in] cookie The cookie that will be used when raspEventListener
*				and raspFreeListener are called
*
*  @param[out] pRaspHandle A unique handle to this session
*
*  @retval	META_SUCCESS  If successful
*
*			    Returns an error in the following cases:
*  @retval	META_MAX_RASP_HANDLES_EXCEEDED Cannot register more listeners
*				for	this xcon handle
*  @retval	META_FAILURE for any other error
*
*  @pre  The xcon handle exists in the system.   	   
*  @post If successful META_EXT_RASP has registered the listeners.
*===========================================================================*/
META_STATUS META_EXT_RASP_RegisterRaspListeners(XCONNECTION					xconHandle,
												META_EXT_RASP_EVENT_LISTENER	raspEventListener,
												META_EXT_RASP_FREE_LISTENER	raspFreeListener,
												META_EXT_RASP_USER_COOKIE		cookie,
												META_EXT_RASP_HANDLE		   *pRaspHandle);

/*===========================================================================*/
/**  @brief Allows META_EXT_RASP clients to un-register a listener with META
*
*  No more notifications will be called for this rasp handle once this 
*  function is called
*  
*  This function should be called only if the RASP allows configuration during
*  run time, otherwise, META_EXT_RASP_RegisterConfigListener should be called
*
*  @param[in] raspHandle handle to rasp session
*
*  @retval	META_SUCCESS  If successful
*
*			    Returns an error in the following cases:
*  @retval	META_INVALID_RASP_HANDLE The rasp handle is invalid
*  @retval    META_LISTENER_NOT_REGISTERED No lister is associated with
*			    this rasp handle
*  @retval	META_FAILURE for any other error
*
*  @pre A notification function was already registered for the given rasp handle
*  @post If successful META_EXT_RASP has un-registered the listeners. RASP handle will
*        be released.
*===========================================================================*/
META_STATUS META_EXT_RASP_UnRegisterRaspListeners(META_EXT_RASP_HANDLE		raspHandle);

/*===========================================================================*/
/**  @brief Allows META_EXT_RASP clients to add RASP events for notification 
*
*  
*  This function should be called only if the RASP allows configuration during
*  run time, otherwise, META_EXT_RASP_RegisterConfigListener should be called
*
*  @param[in] raspHandle handle to rasp session
*  @param[in] pid Pid to filter the requested event 
*  @param[in] raspEventType Type of the RASP events 
*  @param[in] raspEventMask Requested rasp events to notify client
*  @param[in] payloadMask Requested packet payload for the requested rasp events 
*
*  @retval	META_SUCCESS  If successful
*
*			    Returns an error in the following cases:
*  @retval	META_INVALID_RASP_HANDLE The rasp handle is invalid
*  @retval    META_MAX_PIDS_EXCEEDED Cannot add more pids for the xcon 
*				handle that is assicated with the given rasp handle.
*  @retval	META_INVALID_RASP_TYPE in case invalid RASP type in the input
*  @retval	META_FAILURE for any other error
*
*	 @sa	META_EXT_RASP_RemRaspEvent
*===========================================================================*/
META_STATUS META_EXT_RASP_AddRaspEvent(META_EXT_RASP_HANDLE		raspHandle,
									   META_EXT_RASP_PID			pid,
									   META_EXT_RASP_EVENT_TYPE	raspEventType,
									   META_EXT_RASP_EVENT			raspEventMask,
									   META_EXT_RASP_EVENT			payloadMask);



/*===========================================================================*/
/**  @brief Allows META_EXT_RASP clients to remove RASP events for notification 
*
*	 When the RASP is closed, the client is notified and it is the META's 
*  responsibility to remove all clients RASP events.
*  
*  This function should be called only if the RASP allows configuration during
*  run time, otherwise, META_EXT_RASP_RegisterConfigListener should be called
*
*  @param[in] raspHandle handle to rasp session
*  @param[in] pid pid to remove requested event 
*  @param[in] raspEventType Type of the RASP events 
*  @param[in] raspEventMask Rasp events to remove from client's notification
*  @param[in] payloadMask Packet payload to remove from requested rasp events 
*
*  @retval	META_SUCCESS  If successful
*
*			    Returns an error in the following cases:
*  @retval	META_INVALID_RASP_HANDLE The rasp handle is invalid
*  @retval	META_INVALID_RASP_EVENT Cannot remove the event since it
*				wasn't added
*  @retval	META_INVALID_RASP_TYPE in case invalid RASP type in the input
*  @retval	META_FAILURE for any other error
*
*	 @sa	META_EXT_RASP_AddRaspEvent
*===========================================================================*/
META_STATUS META_EXT_RASP_RemRaspEvent(META_EXT_RASP_HANDLE		raspHandle,
									   META_EXT_RASP_PID			pid,         
									   META_EXT_RASP_EVENT_TYPE	raspEventType,
									   META_EXT_RASP_EVENT			raspEventMask, 
									   META_EXT_RASP_EVENT			payloadMask);





/** @} 
* End of group belonging
*/

#endif /* META_EXT_RASP_EVENT_H_ */




