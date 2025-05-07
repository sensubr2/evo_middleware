#ifndef _CA_API_H_
#define _CA_API_H_

#include "CATypes.h"

/*! \file CA_API.h
	
    \brief  ESG<->CAModule Interface
    	  	 
*/


#ifdef  __cplusplus
extern "C" {
#endif


	/*!
		\fn CAHANDLE CA_Init(fApplicationEvent application_event_callback,void* private_data);
		\brief This function ensures that the service is running.
		
		\param[in] application_event_callback	Callback for general events notification.
		\param[in] private_data			Pointer to user-defined private data this pointer will be sent as a
								parameter when the application callback is called. Can be sent as NULL.
		\return CAHANDLE				Handle to CA Module is passed to subsequent calls to CA functions in the API. If CA_Init fails, then the handle is NULL

	*/
	CAHANDLE CA_Init(fApplicationEvent application_event_callback,void* private_data);


	/*!
		\fn CA_STATUS CA_SetApplicationCallback(CAHANDLE handle, fApplicationEvent application_event_callback,void* private_data);
		\brief This function sets application callback.
		
		\param[in] handle  				received from call to  #CA_Init. 
		\param[in] application_event_callback	Callback for general events notification .
		\param[in] private_data  			Pointer to user-defined private data this pointer will be sent as a parameter when the application callback is called. Can be sent as NULL. 
		\return CA_STATUS 			Upon success the function returns #CA_OK, otherwise it returns #CA_ERROR.

		\note To remove the callback, pass NULL in the application_event_callback parameter.
	*/
	CA_STATUS CA_SetApplicationCallback(CAHANDLE handle, fApplicationEvent application_event_callback,void* private_data);


	/*!
		\fn CA_STATUS CA_Detach (CAHANDLE handle)
		\brief This function releases all resources and stops the service.
		
		\param[in] handle  		received from call to #CA_Init.
		\return CA_STATUS	Upon success the function returns #CA_OK, otherwise it returns #CA_ERROR.

	*/
	CA_STATUS CA_Detach(CAHANDLE handle);


	/*!
		\fn CA_STATUS CA_SetEntitlementInfo(CAHANDLE handle,
								CA_COMMAND_TYPE command,
								CA_SESSION_ID session_id, 
								CA_ENTITLEMENT_DATA* data);
		\brief This function adds, updates, and removes entitlement channel in the CA module.
		
		\param[in] handle  		received from call to #CA_Init 
		\param[in] command 		specify type of command (add, update, or remove) 
		\param[in] session_id   	uniquely identify this session in the system scope 
		\param[in] data 		defines where and how exactly to receive entitlement messages 
		\return CA_STATUS	Upon success the function returns #CA_OK, otherwise it returns #CA_ERROR.

	*/
	CA_STATUS CA_SetEntitlementInfo(CAHANDLE handle,
		CA_COMMAND_TYPE command,
		CA_SESSION_ID session_id, 
		CA_ENTITLEMENT_DATA* data);


	/*!
		\fn CA_STATUS CA_AddChannel( CAHANDLE handle,
							CA_SESSION_ID session_id, 
							CA_INT32 stream_count,
							CA_MEDIA_STREAM_ID stream_ids[],
							CA_CHANNEL_DATA* data,
							fChannelStatusEvent event_callback,
							void* private_data
							);    
		\brief This function adds a channel to the CA Module.
		
		\param[in] handle 		Received from call to #CA_Init.
		\param[in] session_id  	Uniquely identify this session in the system scope 
		\param[in] stream_count	number of streams in channel to be added. 
		\param[in] stream_ids	Array of size stream_count with stream ids that compose this channel 
						TDMB: The SCIdS(Component Identifier within Service ) are considered as the stream id . [T5-T003]
						Since SCIdS is only 4 bits, most significant 28 bits are set to 0x00.
						The same Id will be passed to the descrambler and receiver to identify the content.

		\param[in] data  		The specific data to find appropriate control messages stream 
		\param[in] event_callback  	Callback to provide status of this channel 
		\param[in] private_data 	User-defined data to be passed back to user in event callback
		\return CA_STATUS 	Upon success the function returns #CA_OK, otherwise it returns #CA_ERROR.
	*/
	CA_STATUS CA_AddChannel( CAHANDLE handle,
		CA_SESSION_ID session_id, 
		CA_INT32 stream_count,
		CA_MEDIA_STREAM_ID stream_ids[],
		CA_CHANNEL_DATA* data,
		fChannelStatusEvent event_callback,
		void* private_data
		);    

		/*!
		\fn CA_STATUS CA_UpdateChannel( CAHANDLE handle,
							CA_SESSION_ID session_id, 
							CA_INT32 stream_count,
							CA_MEDIA_STREAM_ID stream_ids[],
							CA_CHANNEL_DATA* data
							);    
		\brief This function updates channel referenced by the session ID.
		
		\param[in] handle 		Received from call to #CA_Init.
		\param[in] session_id	uniquely identify this session in the system scope. 
		\param[in] stream_count	number of streams in channel to be added. 
		\param[in] stream_ids	array of size stream_count with stream IDs that compose this channel. 
		\param[in] data		the specific data to find the appropriate control message stream. 
		
		\return CA_STATUS 	Upon success the function returns #CA_OK, otherwise it returns #CA_ERROR.

	*/
	CA_STATUS CA_UpdateChannel( CAHANDLE handle,
		CA_SESSION_ID session_id, // uniquely identify this session
		CA_INT32 stream_count,
		CA_MEDIA_STREAM_ID stream_ids[],
		CA_CHANNEL_DATA* data
		);    

		/*!
		\fn CA_STATUS CA_RemoveChannel( CAHANDLE handle, CA_SESSION_ID session_id );
		\brief This function removes channel referenced by the session ID.
		
		\param[in] handle 		received from call to  #CA_Init 
		\param[in] session_id  	uniquely identify this session in the system scope , same session_id passed in #CA_AddChannel
		\return CA_STATUS 	Upon success the function returns #CA_OK, otherwise it returns #CA_ERROR.
	*/
	CA_STATUS CA_RemoveChannel( CAHANDLE handle, CA_SESSION_ID session_id );


	/*!
		\fn CA_STATUS CA_GetAvailableCAS(CA_UINT32* cas_id);
		\brief 	This function returns  the CAS ID.

		This function can be called before #CA_Init.
		This Function can be called multiple times to retrieve Multiple CAS IDS
		function will return CA_NOT_FOUND to indicate that there are no mre CAS IDs
		
		\param[in,out ] cas_id 		CA system ID   In T-DMB cas_id  refers to  " ShortCASysId"
	
		\return CA_STATUS 	Upon success the function returns #CA_OK, otherwise it returns #CA_NOT_FOUND.
	*/
	CA_STATUS CA_GetAvailableCAS(CA_CAS_ID* cas_id);




#ifdef  __cplusplus
}/*extern "C" {*/
#endif
#endif /* _CA_API_H_*/