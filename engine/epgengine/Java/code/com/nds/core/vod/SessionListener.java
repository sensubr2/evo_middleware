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
*  Project Name        :  VOD over IP
*  Task/Module Name    :  Session
*  File Name           :  SessionListener.java
*  Author              :  Debashish Chatterjee
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   sushovans  $$Date:   Nov 09 2005 13:50:30  $
*
******************************************************************************/

package com.nds.core.vod;

/**
 * <P>This interface is used to handle session events that are triggered to indicate
 * the status of the session. Successful creation of a <CODE> Session
 * </CODE> object does not necessarily mean that a session has been really created with the server.
 * Creation of a session is an asyhnchronous activity. Once the actual session creation
 * is successful a notfication is issued via this interface.
 * The application should attempt to tune to the stream only when <CODE>sessionCreated</CODE> is
 * invoked.
 * </P>
 * For more information see {@link com.nds.core.vod.SessionEvent}.
 */

public interface SessionListener {

    /**
     * Invoked when a new VOD session is created.
     * This method should be used as a trigger to call the com.nds.core.vod.Session.tune()
     * method to tune to the VOD stream that is being used by the active session.
     * @param   event       details of the event that caused the method to be called
     *
     */
    public void sessionCreated(SessionEvent event);

    /**
     * Invoked when the current VOD session is stopped.
     * This method will be called if the com.nds.core.vod.Session.stopSession() method is called
     * OR if the VOD server unexpectedly stops play out for some other reason e.g. server failure.
     * @param   event       details of the event that caused the method to be called
     *
     */
    public void sessionEnded(SessionEvent event);

	/**
	 * Invoked when the current VOD session error occurs.
	 * This method will be passed an error code that can be used to determine the type of error
	 * @param   event       details of the event that caused the method to be called
	 *
	 */
	public void sessionError(SessionEvent event);

	/**
	 * Invoked with the current VOD session to notify the VOD and SRM server
	 * status. The <CODE>ServerStatus</CODE>object can be used to indentify
	 * the status of server as respective client is doing the ping to respective
	 * server periodically. Method <CODE>getStatus()</CODE> can be invoked to
	 * get the ping status of server of respective server type. <CODE>getServerType()</CODE>.
	 */
	public void serverStatus(ServerStatus status);

}

/****************************************************************************
 ********************* END OF Flle ******************************************
 ****************************************************************************/
