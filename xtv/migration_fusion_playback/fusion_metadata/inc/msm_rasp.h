/*
    Copyright (c) NDS Limited 2009
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef MSM_RASP_H_
#define MSM_RASP_H_

#include "system_common.h" /* for SYSTEM_MAKE_COMPONENT_STATUS */
#include "systemlang.h"
#include "nds/xstd.h"
#include "mcm_mediaconn.h" /* for MCM_MEDIACONN_HANDLE */
#include "msm_common.h"

/**
 * @addtogroup MSM_RASP
 *
 * @{
 */

#define MSM_RASP_MAX_RASP_HANDLES  (2)   /*!< @brief The maximum number of rasp handles per MCM handle */

#define MSM_RASP_MAX_PIDS  (16)   /*!< @brief The maximum number of pids per MCM handle */

#define MSM_RASP_INVALID_RASP_HANDLE	0x00000000U	/*!< @brief Invalid RASP handle */

#define MSM_RASP_INVALID_PID			0xFFFFU /*!< @brief Invalid RASP PID */

/* @brief RASP event types for DVB and DSS */
#define MSM_RASP_PAYLOAD_UNIT_START_INDICATOR		0x00000001U /*!< @brief PUSI bit event */
#define MSM_RASP_CHANGES_ES_TO_NOT_SCRAMBLED		0x00000002U /*!< @brief Clear event */
#define MSM_RASP_CHANGES_ES_TO_EVEN_SCRAMBLED		0x00000004U /*!< @brief Even polarity event */
#define MSM_RASP_CHANGES_ES_TO_ODD_SCRAMBLED		0x00000008U /*!< @brief Odd polarity event */
#define MSM_RASP_DISCONTINUITY_INDICATOR			0x00000100U /*!< @brief Discontinuity event */
#define MSM_RASP_RANDOM_ACCESS_INDICATOR			0x00000200U /*!< @brief Random Access Indicator bit event */
#define MSM_RASP_ES_PRIORITY_INDICATOR				0x00000400U /*!< @brief ES Priority indicator event */
#define MSM_RASP_PCR_FLAG							0x00000800U /*!< @brief PCR event */
#define MSM_RASP_OPCR_FLAG							0x00001000U /*!< @brief OPCR event */
#define MSM_RASP_SPLICING_POINT_FLAG				0x00002000U /*!< @brief Splicing point event */
#define MSM_RASP_TRANSPORT_PRIVATE_DATA_FLAG		0x00004000U /*!< @brief Private data event */
#define MSM_RASP_ADAPTATION_FIELD_EXTENSION_FLAG	0x00008000U /*!< @brief Adaptation field event */


#define MSM_RASP_BUNDLE_BOUNDARY					0x00000001U /*!< @brief BB bit event */
#define MSM_RASP_TIME_CODE							0x00000400U /*!< @brief Time code event */
#define MSM_RASP_RTS								0x00000800U /*!< @brief RTS event */
#define MSM_RASP_AUX								0x00001000U /*!< @brief Auxiliary packet event */
#define MSM_RASP_MODIFIABLE							0x00002000U /*!< @brief Modifiable event */
#define MSM_RASP_CURRENT_FIELD						0x00004000U /*!< @brief Current field event */

/* @brief Masks of 8 bit for specific values of flags */
#define MSM_RASP_SPLICE_COUNTDOWN_ZERO			0x00U	/*!< @brief Mask of splice countdown being zero. Note that splice
																countdown can be negative, thus is signed. Take caution with
																making other masks */
/* @brief Sizes of sections in the payload */
#define MSM_RASP_HEADER_SIZE (4)			/*!< @brief Size of the header in bytes */
#define MSM_RASP_ADAPTATION_FIELD_SIZE (2)	/*!< @brief Size of the constant size, first part, of the daptation field in bytes */
#define MSM_RASP_PCR_DATA_SIZE (6)			/*!< @brief Size of the PCR data in bytes */
#define MSM_RASP_OPCR_DATA_SIZE (6)			/*!< @brief Size of the OPCR data in bytes  */

/* End of payload parsing masks */


/** @brief MSM_INDEXER_RaspEvent Defines RASP events */
typedef uint32_t MSM_RASP_EVENT;

/** @brief MSM_RASP_PID */
typedef uint16_t MSM_RASP_PID;

/** @brief MSM_RASP_HANDLE */
typedef uint32_t MSM_RASP_HANDLE;

/** @brief MSM_RASP_USER_COOKIE User Context parameter (aka user cookie) */
typedef uint32_t MSM_RASP_USER_COOKIE;

/** @brief MSM_RASP_FILTER Represents filters on the Msm_rasp level */
typedef enum _MSM_RASP_FILTER
{
	MSM_RASP_FILTER_INVALID		= 0,
	MSM_RASP_FILTER_NONE,
	MSM_RASP_FILTER_SPLICE_COUNTDOWN_ZERO,
	MSM_RASP_FILTER_LAST
} MSM_RASP_FILTER;

/** @brief MSM_RASP_EVENT_TYPE RASP events type */
typedef enum MSM_RASP_EVENT_TYPE_TAG
{
     MSM_RASP_EVENT_TYPE_INVALID  = 0,
     MSM_RASP_EVENT_TYPE_RASP,
     MSM_RASP_EVENT_TYPE_LAST
} MSM_RASP_EVENT_TYPE;


/** @brief MSM_RASP_STATUS different values */
enum MSM_RASP_STAT_VAL
{
	MSM_RASP_STAT_VAL_OK = 0,						
	MSM_RASP_STAT_VAL_ERROR,		
	MSM_RASP_STAT_VAL_MAX_RASP_HANDLES_EXCEEDED,		
	MSM_RASP_STAT_VAL_LISTENER_NOT_REGISTERED,
	MSM_RASP_STAT_VAL_INVALID_LISTENER,		
	MSM_RASP_STAT_VAL_INVALID_RASP_HANDLE,		
	MSM_RASP_STAT_VAL_MAX_PIDS_EXCEEDED,
	MSM_RASP_STAT_VAL_INVALID_PID,
	MSM_RASP_STAT_VAL_INVALID_RASP_EVENT,
	MSM_RASP_STAT_VAL_MCM_CONN_NOT_OPEN,
	MSM_RASP_STAT_VAL_INVALID_RASP_TYPE,
	MSM_RASP_STAT_VAL_MSM_NOT_READY,
	MSM_RASP_STAT_VAL_INVALID_FILTER,
	MSM_RASP_STAT_VAL_LAST
};

/* @brief return status for MSM_INDEXER. All the listed errors below are unrecoverable errors */
#define MSM_RASP_STATUS_OK							(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RASP_IF_ID, SEVERITY_NONE,   MSM_RASP_STAT_VAL_OK))							/*!< @brief Success status  */
#define MSM_RASP_STATUS_ERROR						(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RASP_IF_ID, SEVERITY_SEVERE, MSM_RASP_STAT_VAL_ERROR))						/*!< @brief General failure status */
#define MSM_RASP_STATUS_MAX_RASP_HANDLES_EXCEEDED	(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RASP_IF_ID, SEVERITY_SEVERE, MSM_RASP_STAT_VAL_MAX_RASP_HANDLES_EXCEEDED))	/*!< @brief Cannot register more listeners */
#define MSM_RASP_STATUS_LISTENER_NOT_REGISTERED		(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RASP_IF_ID, SEVERITY_SEVERE, MSM_RASP_STAT_VAL_LISTENER_NOT_REGISTERED))	/*!< @brief No listener is registered for this rasp handle */
#define MSM_RASP_STATUS_INVALID_LISTENER			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RASP_IF_ID, SEVERITY_SEVERE, MSM_RASP_STAT_VAL_INVALID_LISTENER))			/*!< @brief If the given listener is NULL */
#define MSM_RASP_STATUS_INVALID_RASP_HANDLE			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RASP_IF_ID, SEVERITY_SEVERE, MSM_RASP_STAT_VAL_INVALID_RASP_HANDLE))		/*!< @brief Invalid rasp handle */
#define MSM_RASP_STATUS_MAX_PIDS_EXCEEDED			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RASP_IF_ID, SEVERITY_SEVERE, MSM_RASP_STAT_VAL_MAX_PIDS_EXCEEDED))			/*!< @brief Cannot add more pids */
#define MSM_RASP_STATUS_INVALID_PID					(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RASP_IF_ID, SEVERITY_SEVERE, MSM_RASP_STAT_VAL_INVALID_PID))				/*!< @brief Cannot remove the pid since it wasn't added */
#define MSM_RASP_STATUS_INVALID_RASP_EVENT			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RASP_IF_ID, SEVERITY_SEVERE, MSM_RASP_STAT_VAL_INVALID_RASP_EVENT))			/*!< @brief Cannot remove the event since it wasn't added */
#define MSM_RASP_STATUS_INVALID_RASP_TYPE			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RASP_IF_ID, SEVERITY_SEVERE, MSM_RASP_STAT_VAL_INVALID_RASP_TYPE))			/*!< @brief Invalid RASP type */
#define MSM_RASP_STATUS_MSM_NOT_READY				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RASP_IF_ID, SEVERITY_SEVERE, MSM_RASP_STAT_VAL_MSM_NOT_READY))				/*!< @brief MSM is not ready - didn't get PVR runLevelRequest */
#define MSM_RASP_STATUS_MCM_CONN_NOT_OPEN			(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RASP_IF_ID, SEVERITY_SEVERE, MSM_RASP_STAT_VAL_MCM_CONN_NOT_OPEN))			/*!< @brief MSM is not ready - didn't get PVR runLevelRequest */
#define MSM_RASP_STATUS_INVALID_FILTER				(SYSTEM_MAKE_COMPONENT_STATUS(MSM_COMP_ID, MSM_RASP_IF_ID, SEVERITY_SEVERE, MSM_RASP_STAT_VAL_INVALID_FILTER))				/*!< @brief Client violated API rules of filter usage */




/** @brief MSM_INDEXER_RaspEvent Defines RASP event data */
typedef struct MSM_RASP_EVENT_INFO_TAG
{
	xint64_t			packet_number;			/*!< @brief packet number on which the event occured */
	xint64_t			time;					/*!< @brief RASP clock when the event occured */
	MSM_RASP_EVENT		rasp_event_descriptor;	/*!< @brief RASP events */
	MSM_RASP_PID		pid;					/*!< @brief PID of the packet number on which the event occured */
	uint32_t			pcr32;					/*!< @brief PCR clock when the event occured */
	const uint8_t		*pPacket_payload;		/*!< @brief the packet payload of the packect on which the event occured 		
												{SIZEPARAM(payload_length) SIZECONST(UNDEFINED)}*/
	uint16_t			payload_length;			/*!< @brief the length of the packet on which the event occured */
} MSM_RASP_EVENT_INFO;


	
/*===========================================================================*/
/**  @brief A client-supplied callback function that notifies the client 
  *  about new events that were detected in the stream associated with the 
  *  Media Connections. 
  *
  *  The function is registered via the MSM_RASP_EVENT_RegisterEventListener()
  *  method. {ASYNC}
  *
  *  @param[in] rasp_handle A unique handle to this session
  *  @param[in] rasp_event_type Type of RASP event
  *  @param[in] rasp_event_info New RASP events info detected in the stream.
  *  @param[in] cookie cookie The cookie sent with the call to 
  *	 MSM_RASP_RegisterRaspEventListener
  *
  *  @retval void
  *
  *  @sa MSM_RASP_EVENT_RegisterEventListener()
  */
typedef void (*MSM_RASP_EVENT_LISTENER)(MSM_RASP_HANDLE			rasp_handle,
										MSM_RASP_EVENT_TYPE		rasp_event_type,
										MSM_RASP_EVENT_INFO		rasp_event_info,
										MSM_RASP_USER_COOKIE	cookie);


/*===========================================================================*/
/**  @brief A client-supplied callback function that notifies the client that
  *  record was stopped and that the RASP was closed.
  *
  *	 No more events will be sent for this rasp handle after this function is
  *  called. 
  *  The listeners will be removed for this connection and
  *  rasp handle for this session will not be valid anymore {ASYNC}
  *  
  *  @param[in] rasp_handle A unique handle for this session
  *  @param[in] cookie cookie The cookie sent with the call to 
  *	 MSM_RASP_RegisterRaspEventListener
  *
  *  @retval void
  *
  *  @sa MSM_RASP_EVENT_RegisterEventListener()
  */
typedef void (*MSM_RASP_FREE_LISTENER)(MSM_RASP_HANDLE		rasp_handle,
									   MSM_RASP_USER_COOKIE	cookie);




/*===========================================================================*/
/**   @brief Initialises the MSM_RASP interface
	  
	  @retval    MSM_RASP_STATUS_OK If successful,
				 MSM_RASP_STATUS_ERROR otherwise 	  
*/
SYSTEM_STATUS MSM_RASP_Init (void);		

/*===========================================================================*/
/**   @brief Terminates the MSM_RASP interface

	  Terminates the interface and frees all resources

	  @retval    MSM_RASP_STATUS_OK If successful
				 MSM_RASP_STATUS_ERROR otherwise 
*/
SYSTEM_STATUS MSM_RASP_Terminate (void);
	
/*===========================================================================*/
/**  @brief Allows MSM_RASP clients to register listeners with MSM for RASP 
  *  events and RASP close
  *
  *  The MSM will notify the event listener when a new event was detected in the
  *  stream and free the listener when the RASP is closed.
  *  The listeners will be removed for this connection and rasp handle for this
  *  session will not be valid any more once MSM_RASP_FREE_LISTENER is called
  *  if it wasn't already un-registered.
  *
  *  @param[in] MCM_handle The MCM handle of the recording. The listeners will
  *				be activated on this MCM handle
  *  @param[in] rasp_event_listener The listener to be called for each 
  *				requested RASP event
  *  @param[in] rasp_free_listener The listener to be called when RASP is
  *				closed.
  *  @param[in] cookie The cookie that will be used when rasp_event_listener
  *				and rasp_free_listener are called
  *
  *  @param[out] pRasp_handle A unique handle for this session
  *
  *  @retval	MSM_RASP_STATUS_OK  If successful
  *
  *			    Returns an error in the following cases:
  *  @retval	MSM_RASP_STATUS_MAX_RASP_HANDLES_EXCEEDED Cannot register more listeners
  *				for	this MCM handle
  *  @retval	MSM_RASP_STATUS_INVALID_LISTENER If the given function is NULL
  *  @retval	MSM_RASP_STATUS_MCM_CONN_NOT_OPEN If MCM connection was not open
  *				MSM_RASP module
  *  @retval	MSM_RASP_STATUS_ERROR for any other error
  *
  *  @pre  The MCM handle exists in the system.   	   
  *  @post If successful, MSM_RASP has registered the listeners.
  */
SYSTEM_STATUS MSM_RASP_RegisterRaspListeners(MCM_MEDIACONN_HANDLE		MCM_handle,
											 MSM_RASP_EVENT_LISTENER	rasp_event_listener,
											 MSM_RASP_FREE_LISTENER		rasp_free_listener,
											 MSM_RASP_USER_COOKIE		cookie,
											 MSM_RASP_HANDLE		   *pRasp_handle);

/*===========================================================================*/
/**  @brief Allows MSM_RASP clients to register listeners with MSM for RASP 
  *  events and RASP close
  *
  *  The MSM will notify the event listener when a new event was detected in the
  *  stream and free the listener when the RASP is closed.
  *  Unlike MSM_RASP_RegisterRaspListeners, client registering by MSM_RASP_RegisterRaspFilterListeners
  *  will only recieve event listener callback if the event also passes the filter defined by the input param filter.
  *  The filter is in effect for all events added by this client.
  *  The listeners will be removed for this connection and rasp handle for this
  *  session will not be valid any more once MSM_RASP_FREE_LISTENER is called
  *  if it wasn't already un-registered.
  *
  *  @param[in] MCM_handle The MCM handle of the recording. The listeners will
  *				be activated on this MCM handle
  *  @param[in] rasp_event_listener The listener to be called for each 
  *				requested RASP event
  *  @param[in] rasp_free_listener The listener to be called when RASP is
  *				closed.
  *  @param[in] cookie The cookie that will be used when rasp_event_listener
  *				and rasp_free_listener are called
  *  @param[in] filter The filter to check for all events before listener callback
  *
  *  @param[out] pRasp_handle A unique handle for this session
  *
  *  @retval	MSM_RASP_STATUS_OK  If successful
  *
  *			    Returns an error in the following cases:
  *  @retval	MSM_RASP_STATUS_MAX_RASP_HANDLES_EXCEEDED Cannot register more listeners
  *				for	this MCM handle
  *  @retval	MSM_RASP_STATUS_INVALID_LISTENER If the given function is NULL
  *  @retval	MSM_RASP_STATUS_MCM_CONN_NOT_OPEN If MCM connection was not open
  *				MSM_RASP module
  *  @retval	MSM_RASP_STATUS_ERROR for any other error
  *  @retval	MSM_RASP_STATUS_INVALID_FILTER if the filter is invalid
  *
  *  @pre  The MCM handle exists in the system.   	   
  *  @post If successful, MSM_RASP has registered the listeners.
  */


SYSTEM_STATUS MSM_RASP_RegisterRaspFilterListeners(MCM_MEDIACONN_HANDLE		MCM_handle,
											 MSM_RASP_EVENT_LISTENER	rasp_event_listener,
											 MSM_RASP_FREE_LISTENER		rasp_free_listener,
											 MSM_RASP_USER_COOKIE		cookie,
											 MSM_RASP_FILTER			filter,
											 MSM_RASP_HANDLE		   *pRasp_handle);


/*===========================================================================*/
/**  @brief Allows MSM_RASP clients to un-register a listener with MSM
  *
  *  No more notifications will be called for this rasp handle once this 
  *  function is called
  *
  *  @param[in] rasp_handle handle to rasp session
  *
  *  @retval	MSM_RASP_STATUS_OK  If successful
  *
  *			    Returns an error in the following cases:
  *  @retval	MSM_RASP_STATUS_INVALID_RASP_HANDLE The rasp handle is invalid
  *  @retval    MSM_RASP_STATUS_LISTENER_NOT_REGISTERED No listener is associated with
  *			    this rasp handle
  *  @retval	MSM_RASP_STATUS_ERROR for any other error
  *
  *  @pre A notification function was already registered for the given rasp handle
  *  @post If successful MSM_RASP has un-registered the listeners. RASP handle will
  *        be released.
  */

SYSTEM_STATUS MSM_RASP_UnRegisterRaspListeners(MSM_RASP_HANDLE		rasp_handle);

/*===========================================================================*/
/**  @brief Allows MSM_RASP clients to add RASP events for notification 
  *
  *
  *  @param[in] rasp_handle handle to rasp session
  *  @param[in] pid Pid to filter the requested event 
  *  @param[in] rasp_event_type Type of the RASP events 
  *  @param[in] rasp_event_mask Requested rasp events to notify client
  *  @param[in] payload_mask Requested packet payload for the requested rasp events 
  *
  *  @retval	MSM_RASP_STATUS_OK  If successful
  *
  *			    Returns an error in the following cases:
  *  @retval	MSM_RASP_STATUS_INVALID_RASP_HANDLE The rasp handle is invalid
  *  @retval    MSM_RASP_STATUS_MAX_PIDS_EXCEEDED Cannot add more pids for the MCM 
  *				handle that is associated with the given rasp handle.
  *  @retval	MSM_RASP_STATUS_INVALID_RASP_TYPE if invalid RASP type in the input
  *  @retval	MSM_RASP_STATUS_ERROR for any other error
  *
  *	 @sa	MSM_RASP_RemRaspEvent
  */
SYSTEM_STATUS MSM_RASP_AddRaspEvent(MSM_RASP_HANDLE		rasp_handle,
									MSM_RASP_PID		pid,
									MSM_RASP_EVENT_TYPE rasp_event_type,
									MSM_RASP_EVENT		rasp_event_mask,
									MSM_RASP_EVENT		payload_mask);



/*===========================================================================*/
/**  @brief Allows MSM_RASP clients to remove RASP events for notification 
  *
  *	 When the RASP is closed, the client is notified and it is the MSM's 
  *  responsibility to remove all clients' RASP events. 
  *
  *  @param[in] rasp_handle handle to rasp session
  *  @param[in] pid pid to remove requested event 
  *  @param[in] rasp_event_type Type of the RASP events 
  *  @param[in] rasp_event_mask Rasp events to remove from client's notification
  *  @param[in] payload_mask Packet payload to remove from requested rasp events 
  *
  *  @retval	MSM_RASP_STATUS_OK  If successful
  *
  *			    Returns an error in the following cases:
  *  @retval	MSM_RASP_STATUS_INVALID_RASP_HANDLE The rasp handle is invalid
  *  @retval	MSM_RASP_STATUS_INVALID_PID Cannot remove the pid since it	wasn't added
  *  @retval	MSM_RASP_STATUS_INVALID_RASP_EVENT Cannot remove the event since it
  *				wasn't added
  *  @retval	MSM_RASP_STATUS_INVALID_RASP_TYPE if invalid RASP type in the input
  *  @retval	MSM_RASP_STATUS_ERROR for any other error
  *
  *	 @sa	MSM_RASP_AddRaspEvent
  */
SYSTEM_STATUS MSM_RASP_RemRaspEvent(MSM_RASP_HANDLE		rasp_handle,
									MSM_RASP_PID		pid,         
									MSM_RASP_EVENT_TYPE rasp_event_type,
									MSM_RASP_EVENT		rasp_event_mask, 
									MSM_RASP_EVENT		payload_mask);

/*===========================================================================*/               
/**   @brief Returns the current position of the record in time and packet
  *
  *   The last packet that was received form the rasp before calling this API,
  *		i.e. this API doesn't trigger a call to the rasp device.
  *	If no RASP events recieved, return invalid time and packet
  *
  *	  NOTE: This function, return the position including the append point (if exist)
  *		contrary to other functions in MSM_RASP. 
  *		e.g. append point=100, last event=10, the function will return 110
  *
  *  @param[in]		MCM_handle			The MCM handle of active recording.
  *  @param[out]	pTime				the shrec time of the current record position
  *  @param[out]	pPacket_number		the packet number corresponds to the shrec time
  *
  *  @retval	MSM_RASP_STATUS_OK If successful
  *  @retval    MSM_RASP_STATUS_ERROR on error
  */
/*===========================================================================*/
SYSTEM_STATUS MSM_RASP_GetCurrentRecordPosition(
				MCM_MEDIACONN_HANDLE		MCM_handle,
                xint64_t					*pTime,
                xint64_t					*pPacket_number);

/** @} 
    * End of group belonging
    */

#endif /* MSM_RASP_EVENT_H_ */

