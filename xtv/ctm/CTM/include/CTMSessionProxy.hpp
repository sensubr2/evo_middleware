#ifndef _INCLUDE_CTMSESSIONPROXY_HPP_
#define _INCLUDE_CTMSESSIONPROXY_HPP_

#include "CTM.hpp"
#include "CTMSessionServant.hpp"
#include "CTMAsset.hpp"

namespace CTM_NS {

 	/** @brief Implements the proxy role (in the active object pattern) for the CTM session.
	*/
	class CTMSessionProxy : public CTMSession {
	public:
 		/** @brief Default constructor.
		*/
		CTMSessionProxy();

		/*@brief virtual destrutor*/
		virtual ~CTMSessionProxy() {}
		// Asynch methods

		/** @brief Implementation of CTMSession::addStateListener().
		*/
		XSTATUS addStateListener(CTM_LISTENER_HANDLE stateListenerHandle);

		/** @brief Implementation of CTMSession::addProgressListener().
		*/
		XSTATUS addProgressListener(CTM_LISTENER_HANDLE progressListenerHandle);

		/** @brief Implementation of CTMSession::removeStateListener().
		*/
		XSTATUS removeStateListener(CTM_LISTENER_HANDLE listenerHandle);

		/** @brief Implementation of CTMSession::removeProgressListener().
		*/
		XSTATUS removeProgressListener(CTM_LISTENER_HANDLE listenerHandle);

 		/** @brief Implementation of CTMSession::setListener().
		*/
		//XSTATUS setListener(CTMListener* listener);

 		/** @brief Implementation of CTMSession::download().
		*/
		XSTATUS download(CTM_CONTENT_TYPE type);
 		XSTATUS stop();
		/** @brief Implementation of CTMSession::upload().
		*/
		XSTATUS upload(CTM_CONTENT_TYPE type);
 		/** @brief Implementation of CTMSession::close().
		*/
		XSTATUS close();
 		/** @brief Implementation of CTMSession::abort().
		*/
		XSTATUS abort();

		/** @brief Reports progress to the session.
			@param[in] t  The type of component for which progress is reported.
			@param[in] monitorId Id of monitor inside MediaStreamer which originated this progress-report
			@param[in] byteCount Number of bytes that were already tranferred.
			@param[in] timeStamp Number of milliseconds since stream transfer started within the session.
			@param[in] totalFileBytes Total byte count of stream transferred from beginning of file.
			@return CTM_OK if function is successful.
			@return other error status values in case of error.
		*/
		XSTATUS progress(CTM_CONTENT_TYPE t, XULONG monitorId, XI64 byteCount, XULONG timeStamp, XI64 totalFileBytes);

		/** @brief Reports successful start of transfer.
			@return CTM_OK if function is successful.
			@return other error status values in case of error.
		*/
		XSTATUS started();
		/** @brief Reports successful completion of transfer.
			@param[in] t  The type of component for which completion is reported.
			@param[in] byteCount Number of bytes that were tranferred.
			@return CTM_OK if function is successful.
			@return other error status values in case of error.
		*/
		XSTATUS complete(CTM_CONTENT_TYPE t, XI64 byteCount);
		XSTATUS stopped();
		/** @brief Reports failure of transfer.
			@param[in] t  The type of component for which failure is reported.
			@param[in] reason Error code of the failure.
			@return CTM_OK if function is successful.
			@return other error status values in case of error.
		*/
		XSTATUS failure(CTM_CONTENT_TYPE t, XSTATUS reason);
		/** @brief 
			@return CTM_OK if function is successful.
			@return other error status values in case of error.
		*/
		XSTATUS impExpAbortComplete();
		/** @brief Set threshold for ImpExp progress notifications.
			@param[in] threshold  
			@return CTM_OK if function is successful.
			@return other error status values in case of error.
		*/
		XSTATUS setImpexpProgressThreshold(unsigned int threshold);

		/** @brief handles an event from ImpExp.
		@param[in] event  
		@return CTM_OK if function is successful.
		@return other error status values in case of error.
		*/
		XSTATUS impexpCallback(IMPEXP_CALLBACK_EVENT event);

		//Synch methods
		/** @brief Initializes the session.
			@param[in] ieHandle  The ImpExp handle of that session.
			@param[in] xconnection The connection of the session.
			@param[in] request The transfer request for the session.
			@param[in] reason Error code of the failure.
			@return CTM_OK if function is successful.
			@return other error status values in case of error.
		*/
		XSTATUS init(IMPEXP_HANDLE ieHandle, XCONNECTION xconnection,
			CTMTransferRequest* request);
		/** @brief Releases the session.
			@return CTM_OK if function is successful.
			@return other error status values in case of error.
		*/
		XSTATUS release();
 		/** @brief Implementation of CTMSession::setListener().
		*/
		XSTATUS getLastError(XSTATUS* errorCode);
 		/** @brief Implementation of CTMSession::setListener().
		*/
		CTM_SESSION_HANDLE getHandle();
 		/** @brief Implementation of CTMSession::setListener().
		*/
		//CTMListener* getProgressListener();

		/** @brief Retrieves the asset to be transferred by the session.
			@return the asset.
		*/
		CTMAsset* getAsset() { return &asset_; }
		/** @brief Retrieves the servant object that belongs to this proxy.
			@return the servant.
		*/
		CTMSessionServant* getServant() { return &servant_; }

	protected:
		CTMAsset asset_; /**< The asset to be tranferred by this session. */
		CTMSessionServant servant_; /**< The servant object for the proxy. */
	};
}

#endif /* _INCLUDE_CTMSESSIONPROXY_HPP_ */
