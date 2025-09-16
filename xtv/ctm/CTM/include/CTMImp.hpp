/*****************************************************************************\
Copyright (c) NDS Limited 2007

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
 \Purpose: CTM implementation of CTM interface
\*****************************************************************************/

#ifndef _INCLUDE_CTMIMP_HPP_
#define _INCLUDE_CTMIMP_HPP_

/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "CTM.hpp"
#include "CTMSessionProxy.hpp"
#include "storagepool.h"
#include "FT.hpp"

/*****************************************************************************\
\Definitions
\*****************************************************************************/

namespace CTM_NS {

    using namespace NDS_NS;
    using namespace FT_NS;

 	/** @brief Definitions for this class.
	*/
   enum CTMSessionDefs {
		CTM_SESSION_TABLE_SIZE = 4 /**< The maximum number of concurrent sessions. */
	};

 	/** @brief Implementation class of the CTM interface.
	*/
 	class CTMImp : public CTM, StoragePool<CTMSessionProxy, CTM_SESSION_TABLE_SIZE> {
	private:
		friend class CTM;
		// private copy constructor and assignment operator to avoid object copying
 		/** @brief Default constructor.
		*/
		CTMImp();
 		/** @brief Copy constructor.
		*/
		CTMImp(const CTMImp&);
		/*@brief virtual destrutor*/
		virtual ~CTMImp() {}
 		/** @brief Assignment operator.
		*/
		CTMImp& operator= (const CTMImp&);

	public:
 		/** @brief Implementation of CTM::init().
		*/
		XSTATUS init(Queue* queue);
 		/** @brief Implementation of CTM::shutdown().
		*/
		XSTATUS shutdown();
 		/** @brief Implementation of CTM::getQueue().
		*/
		Queue* getQueue(){return queue_;}

 		/** @brief Implementation of CTM::createSession().
		*/
		XSTATUS createSession(IMPEXP_HANDLE impExpSesion, 
			XCONNECTION xconnection, CTMTransferRequest* request,
			CTMSession** session);
 		/** @brief Implementation of CTM::getSessionByHandle().
		*/
        CTMSession* getSessionByHandle(const CTM_SESSION_HANDLE handle);
 		/** @brief Implementation of CTM::getHandleBySession().
		*/
		CTM_SESSION_HANDLE getHandleBySession(CTMSession* session); 
		/** @brief Releases a CTM session.
			@param[in] session  The session to destroy.
			@return CTM_OK if session successfully released.
			@return other error status values in case of error.
		*/
		XSTATUS releaseSession(CTMSession* session);

	private:		
 		/** @brief Clears all internal data.
		*/
		void clear();
		/** @brief Registers all the CTM events in the message processor.
			@return true if registration successful.
			@return false if failed to register.
		*/
		bool eventRegistration();

		Queue* queue_; /**< The task message queue of the CTM. */
	};
}

#endif /* _INCLUDE_CTMIMP_HPP_ */
