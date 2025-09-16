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
  \Purpose: defines C++ variation of CTM API.

\*****************************************************************************/

#ifndef _INCLUDE_CTM_HPP_
#define _INCLUDE_CTM_HPP_

#include "ct_types.h"
#include "xtv.h"
#include "statemachine.h"
#include "Queue.hpp"
#include "ctm_listener.h"
#include "ctm_common.h"
#include "impexp.h"


namespace CTM_NS {

    using namespace NDS_NS;

    class CTMSession;

	/** @brief Interface class for transfer request API.
	*/
	class CTMTransferRequest {
	public:
		virtual XSTATUS addMetadataItem(const char* url, XI64 offset, XI64 length) = 0;
		virtual XSTATUS addContentChunk(const char* url, IMPEXP_ChunkId chunkId) = 0;
		virtual XSTATUS addContentItem(const char* url, XI64 offset, XI64 length) = 0;
	};

	/** @brief Interface class for transfer requests factory object.
	*/
	class CTMTransferRequestFactory {
	public:
		static CTMTransferRequestFactory* getInstance();
		virtual XSTATUS createRequest(CTMTransferRequest** request, int* idx) = 0;
		virtual XSTATUS createRequestFromUrl(const char* url, CTMTransferRequest** request) = 0;
		virtual XSTATUS createRequestFromFolder(const char* url, CTMTransferRequest** request) = 0;
        virtual CTMTransferRequest* getReqByIndex(const int idx) = 0;

	};


	/** @brief Interface class for CTM session API.
	*/
	class CTMSession {
	public:

		/** @brief add a handle to a state listener inside the CTM session. CTM saves this handle, 
			and when needed - forwards state notifications to the associated listener.
		@param[in] stateListenerHandle  The listener to set (handle from pool CTMStateListenerAdapter).
		@return CTM_OK if listener was added successfully.
		@return other error status values in case of error.
		*/
		virtual XSTATUS addStateListener(CTM_LISTENER_HANDLE stateListenerHandle) = 0;

		/** @brief add a handle to a progress listener inside the CTM session. CTM saves this handle, 
			and when needed - forwards progress notifications to the associated listener.
		@param[in] progressListenerHandle  The listener to set (handle from pool CTMProgressListenerAdapter).
		@return CTM_OK if listener was added successfully.
		@return other error status values in case of error.
		*/
		virtual XSTATUS addProgressListener(CTM_LISTENER_HANDLE progressListenerHandle) = 0;

		/** @brief remove a state listener in the CTM session.
		@param[in] listenerHandle  The listener to remove.
		@return CTM_OK if the remove-request was added to queue successfully (asynchronous handling)
		@return other error status values in case of error.
		*/
		virtual XSTATUS removeStateListener(CTM_LISTENER_HANDLE listenerHandle) = 0;

		/** @brief remove a progress listener in the CTM session.
		@param[in] listenerHandle  The listener to remove.
		@return CTM_OK if the remove-request was added to queue successfully (asynchronous handling)
		@return other error status values in case of error.
		*/
		virtual XSTATUS removeProgressListener(CTM_LISTENER_HANDLE listenerHandle) = 0;

		/** @brief Start download of files for the session. Function is asynch and
					result will be returned via listener.
			@param[in] type  The type of component to download in this call.
			@return CTM_OK if download can start.
			@return other error status values in case of error.
		*/
		virtual XSTATUS download(CTM_CONTENT_TYPE type) = 0;
		virtual XSTATUS stop() = 0;
		/** @brief Start upload of files for the session.Function is asynch and
					result will be returned via listener.
			@param[in] type  The type of component to upload in this call.
			@return CTM_OK if upload can start.
			@return other error status values in case of error.
		*/
		virtual XSTATUS upload(CTM_CONTENT_TYPE type) = 0;
		/** @brief Close the session. Function will succeed only if there is no active
					download/upload for this session.
			@return CTM_OK if session can be closed.
			@return other error status values in case of error.
		*/
		virtual XSTATUS close() = 0;
		/** @brief Stop the download/upload of the session. Function is asynch and
					result will be returned via listener.
			@return CTM_OK if session can be aborted.
			@return other error status values in case of error.
		*/
		virtual XSTATUS abort() = 0;
		/** @brief Retrieves the error code for the last error that occurred for 
					the download.
			@param[out] errorCode  The last error code.
			@return CTM_OK if upload can start.
			@return other error status values in case of error.
		*/
		virtual XSTATUS getLastError(XSTATUS* errorCode) = 0;
		/** @brief Retrieves the handle of the session.
			@return handle of the session.
		*/
		virtual CTM_SESSION_HANDLE getHandle() = 0;
		/** @brief Retrieves the progress listener of the session. (assumes there is only one).
			@return Pointer ot the progress listener of the session.
		*/
		//virtual CTMListener* getProgressListener() = 0;
	};

	/** @brief Interface class for the CTM component (singleton).
	*/
	class CTM {
	public:
		/** @brief Retrieve the instance of the CTM object. 
			@return the instance of the CTM singleton.
		*/
		static CTM* getInstance();
		/** @brief Initialize the CTM.
			@param[in] queue  Task message queue for the CTM.
			@return CTM_OK if CTM successfully initialized.
			@return other error status values in case of error.
		*/
		virtual XSTATUS init(Queue* queue) = 0;
		/** @brief Terminates the CTM.
			@return CTM_OK if CTM successfully terminated.
			@return other error status values in case of error.
		*/
		virtual XSTATUS shutdown() = 0;

		/** @brief Creates a CTM session.
			@param[in] ieHandle  ImpExp handle for the session.
			@param[in] xconnection Connection for the session.
			@param[in] request Type and parameters of the transfer request.
			@param[out] The new session created.
			@return CTM_OK if CTM successfully initialized.
			@return other error status values in case of error.
		*/
		virtual XSTATUS createSession(IMPEXP_HANDLE ieHandle, 
			XCONNECTION xconnection, CTMTransferRequest* request,
			CTMSession** session) = 0;
		/** @brief Retrieves the CTM session for a given session handle.
			@param[in] handle  Session handle of the session.
			@return CTM session corresponding to the session handle.
		*/
		virtual CTMSession* getSessionByHandle(const CTM_SESSION_HANDLE handle) = 0; 
		/** @brief Retrieves the CTM session handle for a given CTM session.
			@param[in] session  CTM session.
			@return CTM session handle corresponding to the session.
		*/
		virtual CTM_SESSION_HANDLE getHandleBySession(CTMSession* session) = 0; 
		/** @brief Retrieves the CTM task message queue.
			@return CTM task message queue.
		*/
		virtual NDS_NS::Queue* getQueue() = 0;
	};
}
 
#endif /* _INCLUDE_CTM_HPP_ */
