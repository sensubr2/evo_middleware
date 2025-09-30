
/*===========================================================================*/

/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

 ===========================================================================
  \Purpose: SAM API

 ===========================================================================

 \*****************************************************************************/

#ifndef _ARA_SERVER_H_
#define _ARA_SERVER_H_


/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "xtvser_common.h"
#include "xtvtypes_new_xi64.h"
#include "xtvtypes.h"


/*****************************************************************************\
\Definitions
\*****************************************************************************/


#define ARA_EVENT_GROUP_STREAMING 			0x01         /*!< @brief  this group contains the open and close streming sessions events */
#define ARA_EVENT_GROUP_CONTROL_COMPONENT 	0x02         /*!< @brief  this group contains the open and close server socket events */
#define MAX_CLIENTS_SUPPORTED 				10    		/*!< @brief Based on the supported clients count*/


typedef  XLONG ( *ara_callback)( XLONG eventGroup,void* payload ); /*!< @brief ara registered callback function prototype*/

/*! @brief events supported within the single event group. */
typedef enum _ARA_STREAMING_EVENTS_LIST
{
	ARA_OPEN_STREAMING_SESSION,
	ARA_CLOSE_STREAMING_SESSION,
	ARA_MAX_EVENT_LIST
}ARA_STREAMING_EVENTS_LIST_ENUM;

/*! @brief events supported within the single event group. */
typedef enum _ARA_CONTROL_COMPONENT_EVENTS_LIST
{
	ARA_SERVER_DISABLED,
	ARA_SERVER_ENABLED,
}ARA_CONTROL_COMPONENT_EVENTS_LIST;

typedef enum _ARA_CONTROL_COMP_ENUM {
	ARA_DISABLE_SERVER,
	ARA_ENABLE_SERVER
}ARA_CONTROL_COMP_ENUM;

/*! @brief ara event callback payload format. */
typedef struct _StreamingSessionInfo
{
	XULONG 					IpAddress; /*! @brief Ip address in 32 bit format */
	XCHAR 					folderName[9]; /*! @brief corresponing folder name with null terminated string */
	XCHAR               	unused[3];
}ARA_STREAMING_SESSION_INFO;


/*! @brief ara event callback payload format. */
typedef struct _ARA_CALLBACK_PAYLOAD
{
	ARA_STREAMING_EVENTS_LIST_ENUM 		event; /*! @brief notifies the corresponding event in the event group. */
	ARA_STREAMING_SESSION_INFO 			stStreamingSessionInfo;/*! @brief this structure contains the remote client informations*/

}ARA_CALLBACK_PAYLOAD_STRUCT;

	
/*****************************************************************************\
 \C API - Function bodies
\*****************************************************************************/


/*=========================================================================*/
/**	@brief The ARA_RegisterEvents function. This is used to get a callback for the required evevnts.
*	@param[OUT] pclientID This gives the id of the callback client.This has been used to unregister the corresponding callback. 
*	@param[in] callbackfunction This is the callback  function.
*	@param[in] grouplist. required groups to register for event callbacks.
*	@return XLONG. Status of the api call.For success case return XSTATUS_OK,in failuer case return X_ERROR
*	@comments 
**/

PUBFUNC XSTATUS ARA_RegisterClient(XLONG *pclientID, void *callbackfunction,XULONG grouplist );

/*=========================================================================*/

/*=========================================================================*/
/**	@brief The ARA_UnRegisterClient function. This is used to unregister the client.
*	@param[in] Client_id This gives the id of the client. 
*	@return XLONG. Status of the api call.For success case return XSTATUS_OK,in failuer case return X_ERROR
*	@comments 
**/
PUBFUNC XSTATUS ARA_UnRegisterClient( XLONG clientID );

/*=========================================================================*/ 
/**         @brief The ARA_GetRemotePBClients function. This is used to get list of clients currently playing back content from the device. 
*             @param[in_out] pstreaming_sessions - Pointer to an array of ARA_STREAMING_SESSION_INFO buffers where ARA will fill the active sessions information.
*             @param[in_out] psessions_count - Input is the size of the 'streaming_sessions' array. Output is the number of active sessions filled in the array.  
*             @return  - 
                        XSTATUS_OK - For success. 
                        XSTATUS_OVER_SIZE - the input array size is not enough. 'sessions_count' has the actual count
                         XSTATUS_ERROR - in case of other errors 
*             @comments  
**/ 

PUBFUNC XSTATUS ARA_GetRemoteStreamingClients(  ARA_STREAMING_SESSION_INFO *pstreaming_sessions,XULONG *psessions_count );
/*=========================================================================*/ 
/**         @brief The ARA_ControlComponent function. This is used to control the ARA server componet. 
*             @param[in] enUserControl - This enum is used to enable or disable the server
*             @return  -Status of the api call.For success case return XSTATUS_OK,in failuer case return corresponding error codes
*             @comments  
**/ 


PUBFUNC XSTATUS ARA_ControlComponent( ARA_CONTROL_COMP_ENUM enUserControl );
/*=========================================================================*/ 
/**         @brief The AraSendControlCB function. This is used to send the callback. 
*             @param[in] enEvent - It contains the controlcomponent events list.
*             @return  -Status of the api call.For success case return XSTATUS_OK,in failuer case return corresponding error codes
*             @comments  
**/ 


void AraSendControlCB( ARA_CONTROL_COMPONENT_EVENTS_LIST enEvent);

#endif


