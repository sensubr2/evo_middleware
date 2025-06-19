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
 *  File Name           :  Session.java
 *  Author              :  Jharana Vasavada
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sushovans  $$Date:   Nov 09 2005 13:46:30  $
 *
 ***************************************************************************/

package com.nds.core.epg.session;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.session.Session;
import com.nds.epg.session.SessionConfig;
import com.nds.epg.session.SessionException;
import com.nds.epg.session.SessionInfo;

/**
 * <P>
 * The <CODE>Session</CODE> class provides the ability to an interactive
 * application to transfer content over IP. Content downloads can be of
 * following types:</br> 1. Fully downloaded to disk before playback (CDL)</br>
 * 2. Simultaneous download and playback (PDL)</br> 3. Direct streaming from IP
 * (VOD)</br>
 * 
 * </P>
 * 
 * <P>
 * Please note that Session object should be created only by invoking <CODE>getSession()</CODE>
 * method of SessionManager class. Once a session is actually created with the
 * server,application is notified via the <CODE>sessionStatus()</CODE> method
 * of the <CODE>SessionListener</CODE> object registered by the application.
 * The application should attempt to start the session only when <CODE>sessionStatus()</CODE>
 * of the listener registered has been invoked with a successful session
 * creation msg.
 * </P>
 * 
 * </br> </br> </br> Code Example: </br> </br> </br>
 * 
 */

public class SessionImpl implements Session {

	/**
	 * Session configuration for this session.
	 */
	private SessionConfigImpl sessionConfig = null;

	/**
	 * Session ID of this session.
	 */
	private int sessionID;

	private static final int SESSION_OPERATION_START = 0;

	private static final int SESSION_OPERATION_PAUSE = 1;

	private static final int SESSION_OPERATION_STOP = 2;

	private static final int START_OPTION_INVALID = -1;

	/**
	 * Constructor.
	 * 
	 * @param sessionConfig -
	 *            session configuration, required to create the session.
	 * 
	 * @throws SessionException -
	 *             If session creation fails.
	 * 
	 * @throws InvalidParameterException -
	 *             if session config pass is invalid (null).
	 */
	public SessionImpl(final SessionConfig sessionConfig) throws SessionException,
			InvalidParameterException {

		if (sessionConfig == null) {
			throw new InvalidParameterException(0,
					"Invalid Session Configuration object passed");
		}

		final int sessionID = natCreateIPSession(sessionConfig);

		if (sessionID == JNI.ERROR) {
			throw new SessionException(SessionException.SESSION_INIT_FAILED);
		}

		this.sessionConfig = (SessionConfigImpl) sessionConfig;
		this.sessionID = sessionID;
	}

	/**
	 * Constructor with session ID Parameter. Used while creating session list.
	 * 
	 * @param sessionID -
	 *            session ID.
	 * 
	 * @throws InvalidParameterException -
	 *             if invalid of session ID is passed.
	 */
	public SessionImpl(final int sessionID) throws InvalidParameterException {
		if (sessionID == 0) {
			throw new InvalidParameterException(0, "Invalid session ID passed");
		}
		this.sessionID = sessionID;
	}

	/**
	 * This is called for getting Session Properties.
	 * 
	 * @return SessionConfig structure specifying the properties of the session.
	 */
	public SessionConfig getSessionConfig() throws SessionException {
		if (this.sessionConfig == null) {
			throw new SessionException(
					SessionException.SESSION_CONFIG_NOT_AVAILABLE);
		}
		return this.sessionConfig;
	}

	public SessionInfo getSessionInfo() throws SessionException {
		try {
			return new SessionInfoImpl(sessionID);
		} catch (InvalidParameterException e) {
			throw new SessionException(SessionException.SESSION_ERR,
					"Invalid Session ID");
		}
	}

	/**
	 * Starts an IP download session using the same session object. Its an
	 * Asynchronous API which would get the notification
	 * MSG_NOTIFY_SESSION_STARTED from the interface SessionListener
	 * 
	 * @throws SessionException
	 */
	public void start(final int startOption) throws SessionException {
		final int status = natIPSessionOperation(sessionID, SESSION_OPERATION_START,
				startOption);
		if (status != JNI.OK) {
			throw new SessionException(SessionException.SESSION_ERR,
					"Session Start Failed");
		}

	}

	/**
	 * Pauses the session. Its an Asynchronous API which would get the
	 * notification MSG_NOTIFY_SESSION_STOPPED from the interface
	 * SessionListener
	 * 
	 * @throws SessionException
	 */
	public void pause() throws SessionException {
		final int status = natIPSessionOperation(sessionID, SESSION_OPERATION_PAUSE,
				START_OPTION_INVALID);
		if (status != JNI.OK) {
			throw new SessionException(SessionException.SESSION_ERR,
					"Session Pause Failed");
		}

	}

	/**
	 * Ends the session. Its an Asynchronous API which would get the
	 * notification MSG_NOTIFY_SESSION_DESTROYED from the interface
	 * SessionListener
	 * 
	 * @throws SessionException
	 */
	public void stop() throws SessionException {
		final int status = natIPSessionOperation(sessionID, SESSION_OPERATION_STOP,
				START_OPTION_INVALID);
		if (status != JNI.OK) {
			throw new SessionException(SessionException.SESSION_ERR,
					"Session Stop Failed");
		}
	}

	public int getSessionID() {
		return sessionID;
	}

	/* Latish - Integration changes - override the equals method */
	public boolean equals(final Object obj) {
		boolean isEqual = false;

		if (obj instanceof SessionImpl) {
			if (((SessionImpl) obj).getSessionID() == sessionID) {
				isEqual = true;
			}
		}

		return isEqual;
	}

	private static native int natIPSessionOperation(int sessionID,
			int operation, int startOption);

	private static native int natCreateIPSession(SessionConfig sessionConfig);

}
//[FEATURE_IP_PDL_END]//
