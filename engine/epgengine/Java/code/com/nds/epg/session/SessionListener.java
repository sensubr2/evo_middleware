//[FEATURE_IP_PDL_START]//
/* ***************************************************************************
 *  Copyright (c) 2002  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  IP Progressive Download
 *  Task/Module Name    :  Session
 *  File Name           :  SessionListener.java
 *  Author              :  Jharana Vasavada
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sushovans  $$Date:   Nov 09 2005 13:50:30  $
 *
 ******************************************************************************/

package com.nds.epg.session;

/**
 * <P>
 * This interface is used to handle session events that are triggered to
 * indicate the status change of the session. All notifications related to the
 * <CODE>Session</CODE> object are issued via the <CODE>sessionStatus</CODE>
 * method of this interface. The application should attempt to start the session
 * only when the session has been successfully created. Once a session is ready
 * to play notification has been received, the application can call stream APIs
 * to play the content.
 * </P>
 * 
 */

public interface SessionListener {

	/**
	 * Invoked when a new session event is received.
	 * 
	 * @param session -
	 *            session Object of the associated session.
	 * 
	 * @param sessionStatus -
	 *            The status of the session as notified.
	 */

	public void sessionStatusChanged(Session session,
			SessionStatus sessionStatus);
}


//[FEATURE_IP_PDL_END]//
