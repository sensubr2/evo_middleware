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

#ifndef MSM_IPC_H_
#define MSM_IPC_H_

#include "msm_common.h"
#include "msm_rasp.h"
#include "msm_indexer.h"

#define MSM_IPC_INTERFACE_NAME			"MSM_INTERFACE"	/**< String identifier for the MSM Register interface */
#define MSM_IPC_SERVER_COMP_NAME		"MSMServer"		/**< String identifier of the MSM Server component */
#define MIN_MESSAGE_LENGTH				(100U)

#define MSM_IPC_CALLBACK_NULL           0U
#define MSM_IPC_CALLBACK_ON				1U
/****************************************************************************************
 * MESSAGE TAGS                                                                         *
 ****************************************************************************************/
/**
 * @brief The message TAGs.
 */
	/* ****************************** GENERAL MESSAGES TAGS ****************************** */

#define	MSM_IPC_HAND_SHAKE_CALL_TAG  0U	/*!< @brief Call to hand shake */
#define	MSM_IPC_TERMINATE_TAG        1U	/*!< @brief Call to terminate the IPC thread */


	/* ****************************** MSM RASP MESSAGES TAGS ****************************** */

#define	MSM_RASP_INIT_CALL_TAG					  0x100U /*!< @brief Call to init the interface */
#define MSM_RASP_INIT_RESPONSE_TAG				  0x101U     /*!< @brief Response to init the interface */

#define MSM_RASP_TERMINATE_CALL_TAG				  0x102U	/*!< @brief Call to terminate the interface */
#define MSM_RASP_TERMINATE_RESPONSE_TAG			  0x103U   /*!< @brief Response to terminate the interface */

#define MSM_RASP_REGISTER_LISTENER_CALL_TAG		  0x104U/*!< @brief Call to register RASP listeners */
#define MSM_RASP_REGISTER_LISTENER_RESPONSE_TAG   0x105U   /*!< @brief Response to register RASP listeners */
  
#define MSM_RASP_UNREGISTER_LISTENER_CALL_TAG	  0x106U	/*!< @brief Call to unregister RASP listeners */
#define MSM_RASP_UNREGISTER_LISTENER_RESPONSE_TAG 0x107U	/*!< @brief Response to unregister RASP listeners */

#define MSM_RASP_ADD_EVENT_CALL_TAG				  0x108U    /*!< @brief Call to add a RASP event for notification */
#define MSM_RASP_ADD_EVENT_RESPONSE_TAG			  0x109U    /*!< @brief Response to add a RASP event for notification */

#define MSM_RASP_REMOVE_EVENT_CALL_TAG			  0x10AU    /*!< @brief Call to remove a RASP event for notification */
#define MSM_RASP_REMOVE_EVENT_RESPONSE_TAG		  0x10BU    /*!< @brief Response to remove a RASP event for notification */

#define MSM_RASP_EVENT_NOTIFICATION_CALL_TAG	  0x10CU    	/*!< @brief RASP event notification */
 
#define MSM_RASP_FREE_CALL_TAG					  0x10DU    /*!< @brief RASP free notification */

	/* **************************** MSM INDEXER MESSAGES TAGS **************************** */

#define MSM_INDEXER_INIT_CALL_TAG									0x200U    /*!< @brief Call to init the interface */
#define MSM_INDEXER_INIT_RESPONSE_TAG								0x201U     /*!< @brief Response to init the interface */

#define MSM_INDEXER_TERMINATE_CALL_TAG								0x202U     /*!< @brief Call to terminate the interface */
#define MSM_INDEXER_TERMINATE_RESPONSE_TAG							0x203U    /*!< @brief Response to terminate the interface */

#define MSM_INDEXER_CREATE_INDEX_BY_MCM_CALL_TAG					0x204U    			/*!< @brief Call to create a new index */
#define MSM_INDEXER_CREATE_INDEX_BY_MCM_RESPONSE_TAG				0x205U    		/*!< @brief Response to the call to create a new index */

#define MSM_INDEXER_OPEN_INDEX_BY_MCM_CALL_TAG				        0x206U    		/*!< @brief Call to open an index */
#define MSM_INDEXER_OPEN_INDEX_BY_MCM_RESPONSE_TAG					0x207U    		/*!< @brief Response to open an index */

#define MSM_INDEXER_CLOSE_INDEX_CALL_TAG							0x208U    		/*!< @brief Call to close an index */
#define MSM_INDEXER_CLOSE_INDEX_RESPONSE_TAG						0x209U    		/*!< @brief Response to close an index */

#define MSM_INDEXER_SET_CURRENT_ASSIGNMENT_CALL_TAG					0x20AU    	/*!< @brief Call to set the data of an index 
															 at the current packet */
#define MSM_INDEXER_SET_CURRENT_ASSIGNMENT_RESPONSE_TAG				0x20BU    /*!< @brief Response to set the data of an index 
															 at the current packet */

#define MSM_INDEXER_SET_NEW_ASSIGNMENT_BY_PACKET_CALL_TAG			0x20CU		/*!< @brief Call to set the data of an index
																 at the given packet */
#define MSM_INDEXER_SET_NEW_ASSIGNMENT_BY_PACKET_RESPONSE_TAG		0x20DU	/*!< @brief Response to set the data of an index
															     at the given packet */

#define MSM_INDEXER_GET_NEXT_ASSIGNMENTS_FROM_PACKET_CALL_TAG		0x20EU     /*!< @brief Call to get the next 
															     assignments */
#define MSM_INDEXER_GET_NEXT_ASSIGNMENTS_FROM_PACKET_RESPONSE_TAG	0x20FU     /*!< @brief Response to get the next
																     assignments */

#define MSM_INDEXER_GET_PREV_ASSIGNMENTS_FROM_PACKET_CALL_TAG		0x210U    /*!< @brief Call to get the previous 
																 assignments */
#define MSM_INDEXER_GET_PREV_ASSIGNMENTS_FROM_PACKET_RESPONSE_TAG	0x211U      /*!< @brief Response to get the
																	 previous assignments */
#define MSM_INDEXER_GET_ASSIGNMENT_BY_PACKET_CALL_TAG				0x212U /*!< @brief Call to get the assignment by packet 
																  */
#define MSM_INDEXER_GET_ASSIGNMENT_BY_PACKET_RESPONSE_TAG			0x213U     /*!< @brief Response from get the assignment by packet */

#define MSM_INDEXER_GET_FIRST_ASSIGNMENT_CALL_TAG					0x214U   /*!< @brief Call to get the first 
															  assignments */
#define MSM_INDEXER_GET_FIRST_ASSIGNMENT_RESPONSE_TAG				0x215U   /*!< @brief Response to get the first
															  assignments */

#define MSM_INDEXER_REGISTER_CLOSE_LISTENER_CALL_TAG    			0x216U	/*!< @brief Call to register close listeners */
#define MSM_INDEXER_REGISTER_CLOSE_LISTENER_RESPONSE_TAG   			0x217U	/*!< @brief Response to register close listeners */

#define MSM_INDEXER_IS_LEGACY_RECORDING_CALL_TAG    			0x218U	/*!< @brief Call to is legacy recording */
#define MSM_INDEXER_IS_LEGACY_RECORDING_RESPONSE_TAG   			0x219U	/*!< @brief Response to is legacy recording */

#define MSM_INDEXER_CLOSE_LISTENER_CALL_TAG							0x21AU	/*!< @brief close notification */

#define MSM_INDEXER_GET_CURRENT_ASSIGNMENT_CALL_TAG					0x21BU   /*!< @brief Call to get the current assignments */
#define MSM_INDEXER_GET_CURRENT_ASSIGNMENT_RESPONSE_TAG				0x21CU   /*!< @brief Response to get the current assignments */

#define MSM_INDEXER_GET_LAST_ASSIGNMENT_CALL_TAG					0x21DU   /*!< @brief Call to get the last assignments */
#define MSM_INDEXER_GET_LAST_ASSIGNMENT_RESPONSE_TAG				0x21EU   /*!< @brief Response to get the last assignments */

#define MSM_INDEXER_SET_NEW_ASSIGNMENT_AT_LAST_START_POSITION_CALL_TAG		0x21FU    	
														/*!< @brief Call to set the data of an index at the start (0 or append) packet */
#define MSM_INDEXER_SET_NEW_ASSIGNMENT_AT_LAST_START_POSITION_RESPONSE_TAG	0x220U
														/*!< @brief Response to set the data of an index at the start (0 or append) packet */

#define MSM_INDEXER_GET_ASSIGNMENT_BY_PACKET_IGNORE_BOUNDARIES_CALL_TAG				0x221U /*!< @brief Call to get the assignment by packet 
																	  */
#define MSM_INDEXER_GET_ASSIGNMENT_BY_PACKET_IGNORE_BOUNDARIES_RESPONSE_TAG			0x222U     /*!< @brief Response from get the assignment by packet */
	

	/* ************************** MSM RANGE MESSAGES TAGS ************************** */

#define MSM_RANGE_LISTENER_REGISTER_CALL_TAG            0x300U		/*!< @brief Call register listeners */
#define MSM_RANGE_LISTENER_REGISTER_RESPONSE_TAG		0x301U			/*!< @brief Response Call register listeners */

#define MSM_RANGE_OPEN_PLAYBACK_SESSION_CALL_TAG		0x302U			/*!< @brief Call Open Playback session */
#define MSM_RANGE_OPEN_PLAYBACK_SESSION_RESPONSE_TAG	0x303U				/*!< @brief Response Open Playback session */

#define MSM_RANGE_CLOSE_PLAYBACK_SESSION_CALL_TAG		0x304U			/*!< @brief Call close Playback session */
#define MSM_RANGE_CLOSE_PLAYBACK_SESSION_RESPONSE_TAG	0x305U				/*!< @brief Response close Playback session */

#define MSM_RANGE_REQUEST_RANGE_CALL_TAG				0x306U			/*!< @brief  Call to request range  */
#define MSM_RANGE_REQUEST_RANGE_RESPONSE_TAG			0x307U			/*!< @brief  Response request range  */

#define MSM_RANGE_PREPARE_RANGE_CALL_TAG				0x308U			/*!< @brief  Call to prepare range  */
#define MSM_RANGE_PREPARE_RANGE_RESPONSE_TAG			0x309U		/*!< @brief  Response prepare range  */

#define MSM_RANGE_ACTIVATE_RANGE_CALL_TAG				0x30AU		/*!< @brief  Call to activate range  */
#define MSM_RANGE_ACTIVATE_RANGE_RESPONSE_TAG			0x30BU		/*!< @brief  Response activate range  */

#define MSM_RANGE_RELEASE_RANGE_CALL_TAG		        0x30CU		/*!< @brief  call release range  */
#define MSM_RANGE_RELEASE_RANGE_RESPONSE_TAG		    0x30DU		/*!< @brief  Response release range  */

#define MSM_RANGE_PREPARED_NOTIFICATION_CALL_TAG        0x30EU		/*!< @brief Notifies whether or not a range was prepared */

#define MSM_RANGE_REFRESH_NOTIFICATION_CALL_TAG         0x30FU		  /*!< @brief Notifies whether or not a range was refreshed */

#define MSM_RANGE_SESSION_OPENED_NOTIFICATION_CALL_TAG	0x310U			/*!< @brief  session opened notification*/
  
#define MSM_RANGE_SESSION_CLOSED_NOTIFICATION_CALL_TAG	0x311U			/*!< @brief  session closed notification*/

#define MSM_RANGE_REQUESTED_NOTIFICATION_CALL_TAG		0x312U			/*!< @brief  range requested notification */

#define MSM_RANGE_ACTIVATED_NOTIFICATION_CALL_TAG       0x313U			/*!< @brief  range activated notification */

#define MSM_RANGE_UPDATED_NOTIFICATION_CALL_TAG		    0x314U			/*!< @brief Notifies of a change in a range */

#define MSM_RANGE_RELEASED_NOTIFICATION_CALL_TAG	    0x315U				/*!< @brief Notifies whether or not a range was released */

#define MSM_RANGE_NEW_RANGE_NOTIFICATION_CALL_TAG	    0x316U				/*!< @brief Notifies of a change in a range */

#define MSM_RANGE_NOTIFY_CA_CALL_TAG					0x317U				/*!< @brief  Call NotifyCA  */
#define MSM_RANGE_NOTIFY_CA_RESPONSE_TAG 			    0x318U			/*!< @brief  Response Call NotifyCA  */


#define MSM_RANGE_FIRST_TAG								MSM_RANGE_LISTENER_REGISTER_CALL_TAG /*!< @brief  Used to identify the tag range of the MSM Range requests for the MSM IPC mechanism */
#define MSM_RANGE_LAST_TAG								0x3FFU								 /*!< @brief  Used to identify the tag range of the MSM Range requests for the MSM IPC mechanism */

	/* ************************** MSM QUERY MESSAGES TAGS ************************** */

#define MSM_QUERY_GET_PLAYBACKS_CALL_TAG				0x400U	/*!< @brief Call to get the relevant playbacks */
#define MSM_QUERY_GET_PLAYBACKS_RESPONSE_TAG			0x401U	/*!< @brief Response to get the relevant playbacks */

#define MSM_QUERY_GET_RECORD_CALL_TAG					0x402U	/*!< @brief Call to get the recording */
#define MSM_QUERY_GET_RECORD_RESPONSE_TAG				0x403U	/*!< @brief Response to get the recording */

#define MSM_QUERY_GET_LAST_PACKET_CALL_TAG				0x404U	/*!< @brief Call to get the last start packet */
#define MSM_QUERY_GET_LAST_PACKET_RESPONSE_TAG			0x405U	/*!< @brief Response to get the last start packet */

	/* ************************** MSM REC CA OFFLINE MESSAGES TAGS ************************** */

#define  	MSM_REC_CA_OFFLINE_INIT_CALL_TAG			  0x500U   /*!< @brief Call to init the interface */
#define  	MSM_REC_CA_OFFLINE_INIT_RESPONSE_TAG		  0x501U   /*!< @brief Response to init the interface */

#define  	MSM_REC_CA_OFFLINE_TERMINATE_CALL_TAG		  0x502U   /*!< @brief Call to terminate the interface */
#define  	MSM_REC_CA_OFFLINE_TERMINATE_RESPONSE_TAG     0x503U   /*!< @brief Response to terminate the interface */

#define  	MSM_REC_CA_OFFLINE_OPEN_SESSION_CALL_TAG	  0x504U  /*!< @brief Call to open a session */
#define  	MSM_REC_CA_OFFLINE_OPEN_SESSION_RESPONSE_TAG  0x505U	/*!< @brief Response to open a session */

#define  	MSM_REC_CA_OFFLINE_CLOSE_SESSION_CALL_TAG	  0x506U	 /*!< @brief Call to close a session */
#define  	MSM_REC_CA_OFFLINE_CLOSE_SESSION_RESPONSE_TAG 0x507U	 /*!< @brief Response to close a session */

#define  	MSM_REC_CA_OFFLINE_PREPARE_CALL_TAG			  0x508U  /*!< @brief Call to prepare a session */
#define  	MSM_REC_CA_OFFLINE_PREPARE_RESPONSE_TAG	      0x509U  /*!< @brief Response to prepare a session */

#define  	MSM_REC_CA_OFFLINE_GET_INITIAL_DATA_CALL_TAG  0x50AU	/*!< @brief Call to get initial data */
#define  	MSM_REC_CA_OFFLINE_GET_INITIAL_DATA_RESPONSE_TAG 0x50BU	/*!< @brief Response to get initial data */

#define  	MSM_REC_CA_OFFLINE_GET_STORE_DATA_CALL_TAG	    0x50CU	/*!< @brief Call to get store data */
#define  	MSM_REC_CA_OFFLINE_GET_STORE_DATA_RESPONSE_TAG	0x50DU/*!< @brief Response to get store data */

#define  	MSM_REC_CA_OFFLINE_GET_WRAP_UP_CALL_TAG		    0x50EU  	/*!< @brief Call to wrap up a session */
#define  	MSM_REC_CA_OFFLINE_GET_WRAP_UP_RESPONSE_TAG		0x50FU/*!< @brief Response to wrap up a session */


	/* ************************** MSM SERVICES MESSAGES TAGS ************************** */

#define  	MSM_SERVICES_INIT_CALL_TAG						0x600U  /*!< @brief Call to init the interface */
# define MSM_SERVICES_INIT_RESPONSE_TAG						0x601U    /*!< @brief Response to init the interface */

# define MSM_SERVICES_TERMINATE_CALL_TAG					0x602U    /*!< @brief Call to terminate the interface */
# define MSM_SERVICES_TERMINATE_RESPONSE_TAG				0x603U	/*!< @brief Response to terminate the interface */

# define MSM_SERVICES_OPEN_SESSION_CALL_TAG					0x604U   /*!< @brief Call to open a session */
# define MSM_SERVICES_OPEN_SESSION_RESPONSE_TAG				0x605U	/*!< @brief Response to open a session */

# define MSM_SERVICES_CLOSE_SESSION_CALL_TAG				0x606U    /*!< @brief Call to close a session */
# define MSM_SERVICES_CLOSE_SESSION_RESPONSE_TAG			0x607U    /*!< @brief Response to close a session */

# define MSM_SERVICES_BIND_SESSION_CALL_TAG					0x608U    /*!< @brief Call to bind PDL session with services session */
# define MSM_SERVICES_BIND_SESSION_RESPONSE_TAG				0x609U    /*!< @brief Response to bind PDL session with services session */

# define MSM_SERVICES_REGISTER_LISTENER_CALL_TAG			0x60AU    /*!< @brief Call to register a listener */
# define MSM_SERVICES_REGISTER_LISTENER_RESPONSE_TAG		0x60BU    /*!< @brief Response to register a listener */

# define MSM_SERVICES_CONTROL_FUNC_CALL_TAG					0x60CU    /*!< @brief Call to control function */
# define MSM_SERVICES_CONTROL_FUNC_RESPONSE_TAG				0x60DU    	/*!< @brief Response to control function */

# define MSM_SERVICES_CONTROL_NOTIFICATION_CALL_TAG			0x60EU    /*!< @brief Notifies that processing of the request is done */


#define MSM_IMPORT_FIRST_TAG								MSM_REC_CA_OFFLINE_INIT_CALL_TAG /*!< @brief  Used to identify the tag range of the MSM Import requests for the MSM IPC mechanism */
#define MSM_IMPORT_LAST_TAG									0x6FFU							 /*!< @brief  Used to identify the tag range of the MSM Import requests for the MSM IPC mechanism */



typedef uint32_t MSM_MessageTag;

/****************************************************************************************
 *				                 GENERAL MESSAGES                                       *
 ****************************************************************************************/

/****************************************************************************************/
/**
 * The MSM_IPC_HAND_SHAKE_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message of handshake.

	uint16		 stringLen;
	uint8_t		*string;
 */


/****************************************************************************************
 *								MSM RASP MESSAGES                                       *
 ****************************************************************************************/

/****************************************************************************************/
/**
 * The MSM_RASP_INIT_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Message requesting to init the interface

   uint32_t					ipc_cookie;
 */

/****************************************************************************************/
/**
 * The MSM_RASP_INIT_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message responding to MSM_RASP_INIT_CALL_TAG
 
   uint32_t			ipc_cookie;
   SYSTEM_STATUS	status;
 */

/****************************************************************************************/
/**
 * The MSM_RASP_TERMINATE_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Message requesting to init the interface

   uint32_t					ipc_cookie;
 */

/****************************************************************************************/
/**
 * The MSM_RASP_TERMINATE_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message responding to MSM_RASP_TERMINATE_CALL_TAG
 
   uint32_t			ipc_cookie;
   SYSTEM_STATUS	status;
 */

/****************************************************************************************/
/**
 * The MSM_RASP_REGISTER_LISTENER_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Message requesting to register RASP listeners.
 * The listeners are not passed since they are not valid via IPC.

   uint32_t					ipc_cookie;
   MCM_MEDIACONN_HANDLE		MCM_handle;
   MSM_RASP_USER_COOKIE		cookie;
 */

/****************************************************************************************/
/**
 * The MSM_RASP_REGISTER_LISTENER_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message responding to MSM_RASP_REGISTER_LISTENER_CALL_TAG
 
   uint32_t			ipc_cookie;
   SYSTEM_STATUS	status;		
   MSM_RASP_HANDLE	raspHandle;	
 */

/****************************************************************************************/
/**
 * The MSM_RASP_UNREGISTER_LISTENER_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Message requesting to unregister RASP listeners.
 
   uint32_t				ipc_cookie;
   MSM_RASP_HANDLE		raspHandle;
 */

 /****************************************************************************************/
/**
 * The MSM_RASP_UNREGISTER_LISTENER_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message responding to MSM_RASP_UNREGISTER_LISTENER_CALL_TAG.
 
   uint32_t			ipc_cookie;
   SYSTEM_STATUS	status;
 */

/****************************************************************************************/
/**
 * @brief The MSM_RASP_ADD_EVENT_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Message requesting to add a RASP event for notification.
 
   uint32_t				ipc_cookie;
   MSM_RASP_HANDLE		raspHandle;
   MSM_RASP_PID			pid;
   MSM_RASP_EVENT_TYPE	rasp_event_type;
   MSM_RASP_EVENT		rasp_event_mask;
   MSM_RASP_EVENT		payload_mask;
 */

/****************************************************************************************/
/**
 * @brief The MSM_RASP_ADD_EVENT_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message responding to MSM_RASP_ADD_EVENT_CALL_TAG.
 
   uint32_t				ipc_cookie;
   SYSTEM_STATUS		status;
 */

/****************************************************************************************/
/**
 * @brief The MSM_RASP_REMOVE_EVENT_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Message requesting to remove a RASP event for notification.

   uint32_t				ipc_cookie;
   MSM_RASP_HANDLE		raspHandle;
   MSM_RASP_PID			pid;
   MSM_RASP_EVENT_TYPE	rasp_event_type;
   MSM_RASP_EVENT		rasp_event_mask;
   MSM_RASP_EVENT		payload_mask;
 */

/****************************************************************************************/
/**
 * @brief The MSM_RASP_ADD_REMOVE_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message responding to MSM_RASP_REMOVE_EVENT_CALL_TAG.
 
   uint32_t				ipc_cookie;
   SYSTEM_STATUS		status;
 */

/****************************************************************************************/
/**
 * @brief The MSM_RASP_EVENT_NOTIFICATION_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message sending a RASP event notification.

   MSM_RASP_HANDLE		raspHandle;
   MSM_RASP_EVENT_TYPE	rasp_event_type;
   xint64_t				packet_number;			
   xint64_t				time;					
   MSM_RASP_EVENT		rasp_event_descriptor;	
   MSM_RASP_PID			pid;					
   uint32_t				pcr32;
   uint16_t				payload_length;
   char				   *pPacket_payload;
   MSM_RASP_USER_COOKIE	cookie;
 */

/****************************************************************************************/
/**
 * @brief The MSM_RASP_FREE_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message notifying that the RASP was freed and that no more notification will come.

   MSM_RASP_HANDLE			raspHandle;
   MSM_RASP_USER_COOKIE		cookie;
 */

/****************************************************************************************
 *							MSM INDEXER MESSAGES                                        *
 ****************************************************************************************/

/****************************************************************************************/
/**
 * The MSM_INDEXER_INIT_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Message requesting to init the interface

   uint32_t					ipc_cookie;
 */

/****************************************************************************************/
/**
 * The MSM_INDEXER_INIT_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message responding to MSM_INDEXER_INIT_CALL_TAG
 
   uint32_t			ipc_cookie;
   SYSTEM_STATUS	status;
 */

/****************************************************************************************/
/**
 * The MSM_INDEXER_TERMINATE_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Message requesting to init the interface

   uint32_t					ipc_cookie;
 */

/****************************************************************************************/
/**
 * The MSM_INDEXER_TERMINATE_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message responding to MSM_INDEXER_TERMINATE_CALL_TAG
 
   uint32_t			ipc_cookie;
   SYSTEM_STATUS	status;
 */

/****************************************************************************************/
/**
 * @brief The MSM_INDEXER_CREATE_INDEXER_BY_MCM_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Request to create an index.
 
   uint32_t					ipc_cookie;
   MCM_MEDIACONN_HANDLE		MCM_handle;
   uint16_t					nameLength;
   MSM_INDEXER_INDEX_TYPE   indexType;
   uint8_t				   *pIndex_name;
 */

/****************************************************************************************/
/**
 * @brief The MSM_INDEXER_CREATE_INDEX_BY_MCM_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message responding to MSM_INDEXER_CREATE_INDEX_BY_MCM_CALL_TAG
 
   uint32_t					ipc_cookie;
   SYSTEM_STATUS			status;
   MSM_INDEXER_HANDLE       index_handle;
 */

/****************************************************************************************/

/**
 * @brief The MSM_INDEXER_OPEN_INDEX_BY_MCM_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Request to open an index.
 
   uint32_t					ipc_cookie;
   MCM_MEDIACONN_HANDLE		MCM_handle;
   uint8_t				   *pIndex_name;
 */

/****************************************************************************************/
/**
 * @brief The MSM_INDEXER_OPEN_INDEX_BY_MCM_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message responding to MSM_INDEXER_OPEN_INDEX_BY_MCM_CALL_TAG
 
   uint32_t					ipc_cookie;
   SYSTEM_STATUS			status;
   MSM_INDEXER_HANDLE       index_handle;
 */

/****************************************************************************************/
/**
 * @brief The MSM_INDEXER_CLOSE_INDEX_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Request to close an index.

   uint32_t					ipc_cookie;
   MSM_INDEXER_HANDLE       index_handle;
 */

/****************************************************************************************/
/**
 * @brief The MSM_INDEXER_CLOSE_INDEX_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message responding to MSM_INDEXER_CLOSE_INDEX_CALL_TAG
 
   uint32_t				ipc_cookie;
   SYSTEM_STATUS		status;
 */

/****************************************************************************************/
/**
 * @brief The MSM_INDEXER_SET_CURRENT_ASSIGNMENT_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Request to set a new assignment.

   uint32_t					ipc_cookie;
   MSM_INDEXER_HANDLE		index_handle;
   uint32_t					data_length;
   uint8_t				   *pData;
 */

/****************************************************************************************/
/**
 * @brief The MSM_INDEXER_SET_CURRENT_ASSIGNMENT_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message responding to MSM_INDEXER_SET_CURRENT_ASSIGNMENT_CALL_TAG.

   uint32_t				ipc_cookie;
   SYSTEM_STATUS		status;
 */

/****************************************************************************************/
/**
 * @brief The MSM_INDEXER_SET_NEW_ASSIGNMENT_BY_PACKET_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Request to set a new assignment.

   uint32_t					ipc_cookie;
   MSM_INDEXER_HANDLE		index_handle;
   uint32_t					data_length;
   uint8_t				   *pData;
   xint64_t					position_by_packet;
 */

/****************************************************************************************/
/**
 * @brief The MSM_INDEXER_SET_NEW_ASSIGNMENT_BY_PACKET_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message responding to MSM_INDEXER_SET_NEW_ASSIGNMENT_BY_PACKET_CALL_TAG.

   uint32_t				ipc_cookie;
   SYSTEM_STATUS		status;
 */

/****************************************************************************************/
/**
 * @brief The MSM_INDEXER_GET_NEXT_ASSIGNMENTS_FROM_PACKET_CALL_TAG message payload. 
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Request to get next assignments.

   uint32_t					ipc_cookie;
   MSM_INDEXER_HANDLE		index_handle;
   xint64_t					position_by_packet;
   uint16_t					requested_assignments_count;

  The following field will repeat requested_assignments_count size
   uint32_t					data_length;
 */  

/****************************************************************************************/
/**
 * @brief The MSM_INDEXER_GET_NEXT_ASSIGNMENTS_FROM_PACKET_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message responding to MSM_INDEXER_GET_NEXT_ASSIGNMENTS_FROM_PACKET_CALL_TAG

   uint32_t				ipc_cookie;
   SYSTEM_STATUS		status;
   uint16_t				assignmentsArraySize;

  The following 4 fields will repeat assignmentsArraySize size
   uint32_t				data_length;	    
   uint8_t			   *pData;			
   xint64_t				position_by_time;
   xint64_t				position_by_packet; 
 */

/****************************************************************************************/
/**
 * @brief The MSM_INDEXER_GET_PREV_ASSIGNMENTS_FROM_PACKET_CALL_TAG message payload. 
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Request to get previous assignments.

   uint32_t					ipc_cookie;
   MSM_INDEXER_HANDLE		index_handle;
   xint64_t					position_by_packet;
   uint16_t					requested_assignments_count;

  The following field will repeat requested_assignments_count size
   uint32_t					data_length;
 */  

/****************************************************************************************/
/**
 * @brief The MSM_INDEXER_GET_PREV_ASSIGNMENTS_FROM_PACKET_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message responding to MSM_INDEXER_GET_PREV_ASSIGNMENTS_FROM_PACKET_CALL_TAG

   uint32_t				ipc_cookie;
   SYSTEM_STATUS		status;
   uint16_t				assignmentsArraySize;

  The following 4 fields will repeat assignmentsArraySize size
   uint32_t				data_length;	    
   uint8_t			   *pData;			
   xint64_t				position_by_time;
   xint64_t				position_by_packet; 
 */

/****************************************************************************************/
/**
 * @brief The MSM_INDEXER_GET_ASSIGNMENT_BY_PACKET_CALL_TAG message payload. 
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Request to get assignment by packet.

   uint32_t					ipc_cookie;
   MSM_INDEXER_HANDLE		index_handle;
   xint64_t					position_by_packet
   uint32_t					data_length;
 */  

/****************************************************************************************/
/**
 * @brief The MSM_INDEXER_GET_ASSIGNMENT_BY_PACKET_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message responding to MSM_INDEXER_GET_ASSIGNMENTS_BY_PACKET_CALL_TAG

   uint32_t				ipc_cookie;
   SYSTEM_STATUS		status;
   uint32_t				data_length;	    
   uint8_t			   *pData;			
   xint64_t				position_by_time;
   xint64_t				position_by_packet; 
 */


/****************************************************************************************/
/**
 * @brief The MSM_INDEXER_GET_FIRST_ASSIGNMENT_CALL_TAG message payload. 
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Request to get first assignment.

   uint32_t					ipc_cookie;
   MSM_INDEXER_HANDLE		index_handle;
   uint32_t					data_length;
 */  

/****************************************************************************************/
/**
 * @brief The MSM_INDEXER_GET_FIRST_ASSIGNMENT_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message responding to MSM_INDEXER_GET_FIRST_ASSIGNMENT_CALL_TAG

   uint32_t				ipc_cookie;
   SYSTEM_STATUS		status;
   uint32_t				data_length;	    
   uint8_t			   *pData;			
   xint64_t				position_by_time;
   xint64_t				position_by_packet; 
 */


/****************************************************************************************/
/**
 * The MSM_INDEXER_REGISTER_CLOSE_LISTENER_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Request to notification when the index get closed.

   uint32_t						ipc_cookie; 
   MSM_INDEXER_HANDLE			index_handle;
   MSM_INDEXER_USER_COOKIE		cookie;
 */

/****************************************************************************************/
/**
 * The MSM_INDEXER_REGISTER_CLOSE_LISTENER_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message responding to MSM_INDEXER_REGISTER_CLOSE_LISTENER_CALL_TAG

   uint32_t				ipc_cookie;
   SYSTEM_STATUS			status;
   MSM_INDEXER_HANDLE	index_handle;
 */

/****************************************************************************************/
/**
* The MSM_INDEXER_IS_LEGACY_RECORDING_CALL_TAG message payload.
*
* This message is sent from the CAS Kernel to the MSM.<br>
* Request to check is recording is legacy.

   uint32_t					ipc_cookie; 
   MCM_MEDIACONN_HANDLE	MCM_handle;
*/

/****************************************************************************************/
/**
* The MSM_INDEXER_IS_LEGACY_RECORDING_RESPONSE_TAG message payload.
*
* This message is sent from the MSM to the CAS Kernel.<br>
* Message responding to MSM_INDEXER_IS_LEGACY_RECORDING_CALL_TAG

   uint32_t				ipc_cookie;
   SYSTEM_STATUS		status;
   uint8_t			    intFlagIsLegacy;
*/

/****************************************************************************************/
/**
 * @brief The MSM_INDEXER_CLOSE_LISTENER_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Message notifying that the MSM_INDEXER was closed and that no more notification will come.

   MSM_INDEXER_HANDLE  		index_handle;
   MSM_INDEXER_USER_COOKIE	cookie;
 */

/****************************************************************************************/
/**
 * The MSM_INDEXER_GET_CURRENT_ASSIGNMENT_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Message requesting to get an assignment at the current playback position

   uint32_t				  ipc_cookie;
   MSM_INDEXER_HANDLE 	  index_handle;
   uint32_t				  data_length;
 */

/****************************************************************************************/
/**
 * The MSM_INDEXER_GET_CURRENT_ASSIGNMENT_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message responding to MSM_INDEXER_GET_CURRENT_ASSIGNMENT_CALL_TAG
 
   uint32_t			 ipc_cookie;
   SYSTEM_STATUS	 status;
   uint32_t			 data_length;		 
   uint8_t 			*pData; 		 
   xint64_t			 position_by_time;
   xint64_t			 position_by_packet; 

 */

/****************************************************************************************/
/**
 * The MSM_INDEXER_GET_LAST_ASSIGNMENT_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Message requesting to get the last assignmetn that was recorded for this index_handle

   uint32_t				  ipc_cookie;
   MSM_INDEXER_HANDLE 	  index_handle;
   uint32_t				  data_length;
 */

/****************************************************************************************/
/**
 * The MSM_INDEXER_GET_LAST_ASSIGNMENT_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message responding to MSM_INDEXER_INIT_CALL_TAG
 
   uint32_t			 ipc_cookie;
   SYSTEM_STATUS	 status;
   uint32_t			 data_length;		 
   uint8_t 			*pData; 		 
   xint64_t			 position_by_time;
   xint64_t			 position_by_packet; 
*/

/****************************************************************************************
 *								MSM RANGE MESSAGES                                      *
 ****************************************************************************************/

/****************************************************************************************/
/**
 * @brief The MSM_RANGE_LISTENER_REGISTER_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * request MSM_RANGE_RegisterListeners
 *
     uint32_t					ipc_cookie;
 */

/****************************************************************************************/
/**
 * @brief The MSM_RANGE_LISTENER_REGISTER_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * request MSM_RANGE_RegisterListeners
 *
     uint32_t					ipc_cookie;
	 SYSTEM_STATUS				status;
 */

/****************************************************************************************/
/**
 * @brief The MSM_RANGE_OPEN_PLAYBACK_SESSION_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message sending a session opened notification.

	 uint32_t					ipc_cookie;
	MCM_MEDIACONN_HANDLE		MCM_handle;
	MSM_RANGE_USER_COOKIE		cookie;
 
  
 */
/****************************************************************************************/
/**
 * @brief The MSM_RANGE_OPEN_PLAYBACK_SESSION_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message sending a session opened notification.

	uint32_t					ipc_cookie;
	SYSTEM_STATUS				status;
  
 */
/****************************************************************************************/
/**
 * @brief The MSM_RANGE_CLOSE_PLAYBACK_SESSION_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message sending a session closed notification.

	uint32_t					ipc_cookie;
	MSM_RANGE_SESSION_HANDLE   session_handle;
 
  
 */
/****************************************************************************************/
/**
 * @brief The MSM_RANGE_CLOSE_PLAYBACK_SESSION_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message sending a session closed notification.

    uint32_t					ipc_cookie;
	SYSTEM_STATUS				status;
 
  
 */
/****************************************************************************************/
/**
 * @brief The MSM_RANGE_REQUEST_RANGE_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * request MSM_RANGE_RequestRange
 *
     uint32_t					ipc_cookie;
	MSM_RANGE_SESSION_HANDLE    session_handle, 
	uint16_t				    stream_component,
	xint64_t					range_start_by_packet,
	xint64_t					range_end_by_packet,
	MSM_RANGE_DIRECTION		    direction,
	uint16_t					max_num_of_ranges
 */
/****************************************************************************************/
/**
 * @brief The MSM_RANGE_REQUEST_RANGE_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * response to MSM_RANGE_RequestRange.

	MSM_RANGE_USER_COOKIE		cookie;
	SYSTEM_STATUS				status;
  
 */
/****************************************************************************************/
/**
 * @brief The MSM_RANGE_PREPARE_RANGE_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * request MSM_RANGE_PrepareRange
 *
     uint32_t					ipc_cookie;
	MSM_RANGE_SESSION_HANDLE    session_handle,
	uint16_t				    prepare_ranges_array_size,
	The following field will repeat refresh_data_array_size times
	{
		MSM_RANGE_HANDLE		   pPrepare_ranges_array,
	}
 */
/****************************************************************************************/
/**
 * @brief The MSM_RANGE_PREPARE_RANGE_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * response to MSM_RANGE_PrepareRange.

	MSM_RANGE_USER_COOKIE		cookie;
	SYSTEM_STATUS				status;
  
 */

/****************************************************************************************/
/**
 * @brief The MSM_RANGE_ACTIVATE_RANGE_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * request MSM_RANGE_ActivateRange
 *
     uint32_t					ipc_cookie;
	MSM_RANGE_SESSION_HANDLE    session_handle,
	uint16_t					active_ranges_array_size,
	MSM_RANGE_HANDLE		   *pActive_ranges_array,
				
 */
/****************************************************************************************/
/**
 * @brief The MSM_RANGE_ACTIVATE_RANGE_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * response to MSM_RANGE_ActivateRange.

	MSM_RANGE_USER_COOKIE		cookie;
	SYSTEM_STATUS				status;
  
 */

/****************************************************************************************/
/**
 * @brief The MSM_RANGE_RELEASE_RANGE_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * request MSM_RANGE_ReleaseRange
 *
     uint32_t					ipc_cookie;
	MSM_RANGE_SESSION_HANDLE    session_handle,
	uint16_t					release_ranges_array_size,
	MSM_RANGE_HANDLE		   *pRelease_ranges_array,
				
 */
/****************************************************************************************/
/**
 * @brief The MSM_RANGE_RELEASE_RANGE_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * response to MSM_RANGE_ReleaseRange.

	MSM_RANGE_USER_COOKIE		cookie;
	SYSTEM_STATUS				status;
  
 */
 
/****************************************************************************************/
/**
 * @brief The MSM_RANGE_SESSION_OPENED_NOTIFICATION_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Message sending a session opened notification.

   MSM_RANGE_SESSION_HANDLE  session_handle;
   MCM_MEDIACONN_HANDLE		 MCM_handle;
   MSM_RANGE_USER_COOKIE	 cookie;
   MSM_RANGE_STATUS			 status;
  
 */

/****************************************************************************************/
/**
 * @brief The MSM_RANGE_SESSION_CLOSED_NOTIFICATION_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Message sending a session closed notification.

   MSM_RANGE_SESSION_HANDLE   session_handle;
   MSM_RANGE_USER_COOKIE	  cookie;
   MSM_RANGE_STATUS			  status;
  
 */
/****************************************************************************************/
/**
 * @brief The MSM_RANGE_REQUESTED_NOTIFICATION_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Message sending a range requested notification.

	MSM_RANGE_SESSION_HANDLE    session_handle;
	uint16_t				    ranges_array_size_1;

	The following fields will repeat ranges_array_size_1 size
	{
	MSM_RANGE_HANDLE		range_handle;
	xint64_t				lowPktNum;
	xint64_t				lowTime;
	xint64_t				highPktNum;
	xint64_t				highTime;
	uint16_t				ranges_array_size_2;

	The following field will repeat ranges_array_size_2 size
	MSM_RANGE_HANDLE		range_handle;
	}
    
	uint32_t				    synch_number,
	MSM_RANGE_USER_COOKIE	    cookie,
	SYSTEM_STATUS				status
  
 */

/****************************************************************************************/
/**
* @brief The MSM_RANGE_UPDATED_NOTIFICATION_CALL_TAG message payload.
*
* This message is sent from the CAS Kernel to the MSM.<br>
* Message sending a range update notification.

MSM_RANGE_SESSION_HANDLE    session_handle;
uint16_t				    ranges_array_size_1;

The following fields will repeat ranges_array_size_1 size
{
MSM_RANGE_HANDLE		range_handle;
xint64_t				lowPktNum;
xint64_t				lowTime;
xint64_t				highPktNum;
xint64_t				highTime;
uint16_t				ranges_array_size_2;

The following field will repeat ranges_array_size_2 size
MSM_RANGE_HANDLE		range_handle;
}

MSM_RANGE_USER_COOKIE	    cookie,

*/

/****************************************************************************************/
/**
* @brief The MSM_RANGE_NEW_RANGE_NOTIFICATION_CALL_TAG message payload.
*
* This message is sent from the CAS Kernel to the MSM.<br>
* Message sending a new range notification.


MSM_RANGE_SESSION_HANDLE    session_handle;
uint16_t				  stream_component;
uint32_t				  synch_number;
MSM_RANGE_USER_COOKIE	  cookie;

*/
/****************************************************************************************/
/**
 * @brief The MSM_RANGE_ACTIVATED_NOTIFICATION_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Message sending a range activated notification.

	MSM_RANGE_SESSION_HANDLE      session_handle,
	uint16_t				      ranges_array_size,

	The following field will repeat ranges_array_size times
	{
	MSM_RANGE_HANDLE		range_handle;	
	SYSTEM_STATUS			status;		
	}
	MSM_RANGE_USER_COOKIE	      cookie,
	SYSTEM_STATUS		          status
  
 */

/****************************************************************************************/
/**
 * @brief The MSM_RANGE_PREPARED_NOTIFICATION_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Message sending a range prepared notification.

	MSM_RANGE_SESSION_HANDLE      session_handle,	
	uint16_t				      ranges_array_size,

	The following field will repeat ranges_array_size times

	MSM_RANGE_HANDLE		range_handle;	
	SYSTEM_STATUS			status;	

	
	MSM_RANGE_USER_COOKIE	      cookie,
	SYSTEM_STATUS		          status
  
 */

/****************************************************************************************/
/**
 * @brief The MSM_RANGE_RELEASED_NOTIFICATION_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Message sending a range released notification.

	MSM_RANGE_SESSION_HANDLE      session_handle,	
	uint16_t				      ranges_array_size,

	The following field will repeat ranges_array_size times

	MSM_RANGE_HANDLE		range_handle;	
	SYSTEM_STATUS			status;	

	
	MSM_RANGE_USER_COOKIE	      cookie,
	SYSTEM_STATUS		          status
  
 */

/****************************************************************************************/
/**
 * @brief The MSM_RANGE_REFRESH_NOTIFICATION_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Message sending a range refreshed notification.

	MSM_RANGE_SESSION_HANDLE      session_handle,
	uint16_t					refresh_data_array_size,

	The following field will repeat refresh_data_array_size times
	{
		MSM_RANGE_HANDLE			range_handle;	
		MSM_RANGE_REFRESH_ACTION	refreshAction;
	}
	MSM_RANGE_USER_COOKIE	      cookie,
	  
 */
/****************************************************************************************/
/**
 * @brief The MSM_RANGE_NOTIFY_CA_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * request MSM_RANGE_NotifyCA
 *
     uint32_t					ipc_cookie;
	 MCM_MEDIACONN_HANDLE		MCM_handle,
	 CAMM_CAProviderId			provId
 */
/****************************************************************************************/
/**
 * @brief The MSM_RANGE_NOTIFY_CA_RESPONSE_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * response to MSM_RANGE_NOTIFY_CA.

	MSM_RANGE_USER_COOKIE		cookie;
	SYSTEM_STATUS				status;
  
 */

/****************************************************************************************
*								MSM QUERY MESSAGES                                      *
****************************************************************************************/

/****************************************************************************************/
/**
* @brief The MSM_QUERY_GET_PLAYBACKS_CALL_TAG message payload.
*
* This message is sent from the CAS Kernel to the MSM.<br>
* Get playback handles

uint32_t					ipc_cookie;
MCM_MEDIACONN_HANDLE		MCM_record_handle;
uint8_t						arrayLength;


*/
/****************************************************************************************/
/**
* @brief The MSM_QUERY_GET_PLAYBACKS_RESPONSE_TAG message payload.
*
* This message is sent from the MSM to the CAS Kernel.<br>
* response to MSM_QUERY_GET_PLAYBACKS_CALL_TAG

uint32_t					ipc_cookie;
SYSTEM_STATUS				status;
uint8_t						arrayLength;

The following field will repeat arrayLength size
MCM_MEDIACONN_HANDLE		MCM_playback_handle;

*/

/****************************************************************************************/
/**
* @brief The MSM_QUERY_GET_RECORD_CALL_TAG message payload.
*
* This message is sent from the CAS Kernel to the MSM.<br>
* Get record handle

uint32_t					ipc_cookie;
MCM_MEDIACONN_HANDLE		MCM_playback_handle;


*/
/****************************************************************************************/
/**
* @brief The MSM_QUERY_GET_RECORD_RESPONSE_TAG message payload.
*
* This message is sent from the MSM to the CAS Kernel.<br>
* response to MSM_QUERY_GET_RECORD_CALL_TAG.

uint32_t					ipc_cookie;
SYSTEM_STATUS				status;
MCM_MEDIACONN_HANDLE		MCM_record_handle;

*/

/****************************************************************************************/
/**
* @brief The MSM_QUERY_GET_LAST_PACKET_CALL_TAG message payload.
*
* This message is sent from the CAS Kernel to the MSM.<br>
* Get last record packet.

uint32_t					ipc_cookie;
MCM_MEDIACONN_HANDLE		MCM_record_handle;


*/
/****************************************************************************************/
/**
* @brief The MSM_QUERY_GET_LAST_PACKET_RESPONSE_TAG message payload.
*
* This message is sent from the MSM to the CAS Kernel.<br>
* response to MSM_QUERY_GET_LAST_PACKET_CALL_TAG.

uint32_t					ipc_cookie;
SYSTEM_STATUS				status;
xint64_t					pkt;

*/



/****************************************************************************************
 *								MSM REC CA OFFLINE MESSAGES                             *
 ****************************************************************************************/

/****************************************************************************************/
/**
 * The MSM_REC_CA_OFFLINE_INIT_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message requesting to init the interface

   uint32_t					ipc_cookie;
 */

/****************************************************************************************/
/**
 * The MSM_REC_CA_OFFLINE_INIT_RESPONSE_TAG message payload.
 *
 * This message is sent from the CAS kernel to the MSM.<br>
 * Message responding to MSM_REC_CA_OFFLINE_INIT_CALL_TAG
 
   uint32_t			ipc_cookie;
   SYSTEM_STATUS	status;
 */

/****************************************************************************************/
/**
 * The MSM_REC_CA_OFFLINE_TERMINATE_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message requesting to terminate the interface

   uint32_t					ipc_cookie;
 */

/****************************************************************************************/
/**
 * The MSM_REC_CA_OFFLINE_TERMINATE_RESPONSE_TAG message payload.
 *
 * This message is sent from the CAS kernel to the MSM.<br>
 * Message responding to MSM_REC_CA_OFFLINE_TERMINATE_CALL_TAG
 
   uint32_t			ipc_cookie;
   SYSTEM_STATUS	status;
 */

/****************************************************************************************/
/**
 * @brief The MSM_REC_CA_OFFLINE_OPEN_SESSION_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message sending a request to open a session

	uint32_t							ipc_cookie;
	MCM_MEDIACONN_HANDLE				MCM_handle;
	MSM_REC_CA_OFFLINE_ACTIVITY			activity;
 
  
 */
/****************************************************************************************/
/**
 * @brief The MSM_REC_CA_OFFLINE_OPEN_SESSION_RESPONSE_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * response to MSM_REC_CA_OFFLINE_OPEN_SESSION_CALL_TAG

	uint32_t							ipc_cookie;
	SYSTEM_STATUS						status;
	MSM_REC_CA_OFFLINE_SESSION_HANDLE   session_handle
  
 */

/****************************************************************************************/
/**
 * @brief The MSM_REC_CA_OFFLINE_CLOSE_SESSION_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message sending a request to close a session

	uint32_t							ipc_cookie;
	MSM_REC_CA_OFFLINE_SESSION_HANDLE   session_handle;
 
  
 */
/****************************************************************************************/
/**
 * @brief The MSM_REC_CA_OFFLINE_CLOSE_SESSION_RESPONSE_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * response to MSM_REC_CA_OFFLINE_CLOSE_SESSION_CALL_TAG.

    uint32_t					ipc_cookie;
	SYSTEM_STATUS				status;
 
  
 */

/****************************************************************************************/
/**
 * @brief The MSM_REC_CA_OFFLINE_PREPARE_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message sending a request to prepare a session

	uint32_t							ipc_cookie;
	MSM_REC_CA_OFFLINE_SESSION_HANDLE   session_handle;
	MSM_REC_CA_OFFLINE_PMT_FORMAT       pmt_format;
	uint32_t							PMT_length;
	void							   *pPMT_data;
	uint8_t								pid_info_arr_len;
 
  
 */
/****************************************************************************************/
/**
 * @brief The MSM_REC_CA_OFFLINE_PREPARE_RESPONSE_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * response to MSM_REC_CA_OFFLINE_PREPARE_CALL_TAG.

    uint32_t							ipc_cookie;
	SYSTEM_STATUS						status;
	uint8_t								pid_info_arr_len;

  The following 2 fields will repeat infoArrayLength size
    MSM_REC_CA_OFFLINE_PID				es_pid;
	MSM_REC_CA_OFFLINE_PID				ecm_pid;

	uint32_t						    max_data_length,
	uint32_t						    record_info_array_length
 
  
 */

/****************************************************************************************/
/**
 * @brief The MSM_REC_CA_OFFLINE_GET_INITIAL_DATA_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message sending a request to get initial data

	uint32_t							ipc_cookie;
	MSM_REC_CA_OFFLINE_SESSION_HANDLE   session_handle;
	xint64_t							position_by_packet,
	xint64_t							position_by_time,
	MSM_REC_CA_OFFLINE_PMT_FORMAT       pmt_format;
	uint32_t							PMT_length;
	void							   *pPMT_data;
	uint8_t								infoArrayLength;

  The following field will repeat infoArrayLength size
    uint32_t							data_length; 
  
 */
/****************************************************************************************/
/**
 * @brief The MSM_REC_CA_OFFLINE_GET_INITIAL_DATA_RESPONSE_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * response to MSM_REC_CA_OFFLINE_GET_INITIAL_DATA_CALL_TAG.

    uint32_t				ipc_cookie;
	SYSTEM_STATUS			status;
	uint8_t					infoArrayLength;

   The following 6 fields will repeat infoArrayLength size
   uint8_t				nameLength;
   uint8_t			   *pIndex_name
   uint32_t				data_length;	    
   uint8_t			   *pData;			
   xint64_t				position_by_time;
   xint64_t				position_by_packet;
 

 */

/****************************************************************************************/
/**
 * @brief The MSM_REC_CA_OFFLINE_GET_STORE_DATA_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message sending a request to get store data

	uint32_t							ipc_cookie;
	MSM_REC_CA_OFFLINE_SESSION_HANDLE   session_handle;
	MSM_REC_CA_OFFLINE_CA_DATA_TYPE		type;
	xint64_t							position_by_packet,
	xint64_t							position_by_time,
	MSM_REC_CA_OFFLINE_PID				pid;
	uint32_t							ca_data_length;
	void							   *pCa_data;
	uint8_t								infoArrayLength;

  The following field will repeat infoArrayLength size
    uint32_t							data_length; 
  
 */
/****************************************************************************************/
/**
 * @brief The MSM_REC_CA_OFFLINE_GET_STORE_DATA_RESPONSE_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * response to MSM_REC_CA_OFFLINE_GET_STORE_DATA_CALL_TAG.

    uint32_t				ipc_cookie;
	SYSTEM_STATUS			status;
	uint8	_t				infoArrayLength;

   The following 6 fields will repeat infoArrayLength size
   uint8_t				nameLength;
   uint8_t			   *pIndex_name
   uint32_t				data_length;	    
   uint8_t			   *pData;			
   xint64_t				position_by_time;
   xint64_t				position_by_packet;
 
  
 */

/****************************************************************************************/
/**
 * @brief The MSM_REC_CA_OFFLINE_GET_WRAP_UP_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message sending a request to wrap up a session

	uint32_t							ipc_cookie;
	MSM_REC_CA_OFFLINE_SESSION_HANDLE   session_handle;
	uint8_t								infoArrayLength;

  The following field will repeat infoArrayLength size
    uint32_t							data_length; 
  
 */
/****************************************************************************************/
/**
 * @brief The MSM_REC_CA_OFFLINE_GET_WRAP_UP_RESPONSE_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * response to MSM_REC_CA_OFFLINE_GET_WRAP_UP_CALL_TAG.

    uint32_t				ipc_cookie;
	SYSTEM_STATUS			status;
	uint8	_t				infoArrayLength;

   The following 6 fields will repeat infoArrayLength size
   uint8_t				nameLength;
   uint8_t			   *pIndex_name
   uint32_t				data_length;	    
   uint8_t			   *pData;			
   xint64_t				position_by_time;
   xint64_t				position_by_packet;
 
  
 */

/********************************************w********************************************
 *								MSM SERVICES MESSAGES                                   *
 ****************************************************************************************/

/****************************************************************************************/
/**
 * The MSM_SERVICES_INIT_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message requesting to init the interface

   uint32_t					ipc_cookie;
 */

/****************************************************************************************/
/**
 * The MSM_SERVICES_INIT_RESPONSE_TAG message payload.
 *
 * This message is sent from the CAS kernel to the MSM.<br>
 * Message responding to MSM_SERVICES_INIT_CALL_TAG
 
   uint32_t			ipc_cookie;
   SYSTEM_STATUS	status;
 */

/****************************************************************************************/
/**
 * The MSM_SERVICES_TERMINATE_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message requesting to terminate the interface

   uint32_t					ipc_cookie;
 */

/****************************************************************************************/
/**
 * The MSM_SERVICES_TERMINATE_RESPONSE_TAG message payload.
 *
 * This message is sent from the CAS kernel to the MSM.<br>
 * Message responding to MSM_SERVICES_TERMINATE_CALL_TAG
 
   uint32_t			ipc_cookie;
   SYSTEM_STATUS	status;
 */

/****************************************************************************************/
/**
 * @brief The MSM_SERVICES_OPEN_SESSION_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message sending a request to open a session

	uint32_t							ipc_cookie;
 
  
 */
/****************************************************************************************/
/**
 * @brief The MSM_SERVICES_OPEN_SESSION_RESPONSE_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * response to MSM_SERVICES_OPEN_SESSION_CALL_TAG

	uint32_t							ipc_cookie;
	SYSTEM_STATUS						status;
	MSM_SERVICES_SESSION_HANDLE			session_handle
  
 */

/****************************************************************************************/
/**
 * @brief The MSM_SERVICES_CLOSE_SESSION_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message sending a request to close a session

	uint32_t							ipc_cookie;
	MSM_SERVICES_SESSION_HANDLE			session_handle;
 
  
 */
/****************************************************************************************/
/**
 * @brief The MSM_SERVICES_CLOSE_SESSION_RESPONSE_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * response to MSM_SERVICES_CLOSE_SESSION_CALL_TAG.

    uint32_t					ipc_cookie;
	SYSTEM_STATUS				status;
 
  
 */

/****************************************************************************************/
/**
 * @brief The MSM_SERVICES_BIND_SESSION_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message sending a request to bind a session

	uint32_t							ipc_cookie;
	MSM_SERVICES_SESSION_HANDLE			session_handle;
	MSM_REC_CA_OFFLINE_SESSION_HANDLE	offline_session_h;
 
  
 */
/****************************************************************************************/
/**
 * @brief The MSM_SERVICES_BIND_SESSION_RESPONSE_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * response to MSM_SERVICES_BIND_SESSION_CALL_TAG.

    uint32_t					ipc_cookie;
	SYSTEM_STATUS				status;
 
  
 */

/****************************************************************************************/
/**
 * The MSM_SERVICES_REGISTER_LISTENER_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message requesting to register control function listener
 * The listener is not passed since they are not valid via IPC.

   uint32_t							ipc_cookie;
   MSM_SERVICES_SESSION_HANDLE		session_handle;
   MSM_SERVICES_USER_COOKIE			cookie;
 */

/****************************************************************************************/
/**
 * The MSM_SERVICES_REGISTER_LISTENER_RESPONSE_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Message responding to MSM_SERVICES_REGISTER_LISTENER_CALL_TAG
 
   uint32_t			ipc_cookie;
   SYSTEM_STATUS	status;		
   
 */

/****************************************************************************************/
/**
 * @brief The MSM_SERVICES_CONTROL_FUNC_CALL_TAG message payload.
 *
 * This message is sent from the MSM to the CAS Kernel.<br>
 * Message sending a request for control function

	uint32_t							ipc_cookie;
	MSM_SERVICES_SESSION_HANDLE			session_handle;
	MSM_SERVICES_REQUEST_TYPE			request_type;
	uint32_t							data_length,
	void							   *pData,
	uint32_t							additional_data_length,
	uint8_t							   *pAdditional_data 
  
 */

/****************************************************************************************/
/**
 * @brief The MSM_SERVICES_CONTROL_FUNC_RESPONSE_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * response to MSM_SERVICES_CONTROL_FUNC_CALL_TAG.

    uint32_t				ipc_cookie;
	SYSTEM_STATUS			status;
  
 */

/****************************************************************************************/
/**
 * @brief The MSM_SERVICES_CONTROL_NOTIFICATION_CALL_TAG message payload.
 *
 * This message is sent from the CAS Kernel to the MSM.<br>
 * Message sending a notification that processing is complete

	MSM_SERVICES_SESSION_HANDLE			session_handle;
	SYSTEM_STATUS						status;
	MSM_SERVICES_REQUEST_TYPE			request_type;
	uint32_t							data_length,
	void							   *pData,
	uint32_t							additional_data_length,
	uint8_t							   *additional_data 
	MSM_SERVICES_USER_COOKIE			cookie;

  
 */

/****************************************************************************************
 * END                                                                                  *
 ****************************************************************************************/

#endif


