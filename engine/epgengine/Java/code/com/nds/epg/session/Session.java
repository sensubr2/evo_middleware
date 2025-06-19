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

package com.nds.epg.session;

/**
 * <P>
 * The <CODE>Session</CODE> interface provides the ability to the user to
 * manage and control progressive download of the content.
 * </P>
 * 
 * <P>
 * Please note that Session object should be created only by invoking
 * {@link SessionManager#createSession(SessionConfig)}. If the mode is
 * {@link PDLSettings#MODE_MANUAL} then application should call Session.start()
 * method to start the content download. If the mode is
 * {@link PDLSettings#MODE_AUTOMATIC} then the start of download will happen
 * implicitly. Once a session is actually created, application is notified via
 * the {@link SessionListener#sessionStatusChanged(Session, SessionStatus)}.
 * The session listener has to be registered by application to be notified. The
 * application should attempt to start the session only when <CODE>sessionStatus()</CODE>
 * of the listener registered has been invoked with a successful session
 * creation message.
 * </P>
 * 
 * <P>
 * Session configration can be got using {@link Session#getSessionConfig()}
 * which returns a <CODE>SessionConfig</CODE> object Session info can be
 * retrieved using {@link Session#getSessionInfo()} which returns a <CODE>SessionInfo</CODE>
 * object. See {@link SessionConfig} and {@link SessionInfo}.
 * </P>
 * 
 * <P>
 * Session download can be started using{@link Session#start(int)}. <CODE>SessionListner</CODE>
 * sends MSG_NOTIFY_SESSION_STARTED notification when session download starts.
 * Downloading a session can be paused using {@link Session#pause()}. <CODE>SessionListner</CODE>
 * sends MSG_NOTIFY_SESSION_STOPPED notification when session download is
 * stopped. Downloading a session can be stopped/destroyed using
 * {@link Session#stop()}.<CODE>SessionListner</CODE> sends
 * MSG_NOTIFY_SESSION_DESTROYED notification when session download destroyed.
 * </P>
 * 
 */

public interface Session {

	/**
	 * Option to start the download session immediately. To be used with
	 * {@link Session#start(int)} method.
	 */
	public static final int START_OPTION_START_NOW = 0;

	/**
	 * Option to start the download session in turn, i.e. according to queue
	 * order. To be used with {@link Session#start(int)} method.
	 */
	public static final int START_OPTION_START_IN_TURN = 1;

	/**
	 * This is called for getting Session Configuration that was used for
	 * session creation.
	 * 
	 * @return SessionConfig - Session Configuration corresponding to this
	 *         session.
	 * @throws SessionException
	 *             if the session config is not available.
	 * @see SessionConfig
	 */
	public SessionConfig getSessionConfig() throws SessionException;

	/**
	 * This is called for getting Session Information.
	 * 
	 * @return SessionInfo - Session Information correspoding to this session.
	 * 
	 * @throws SessionException
	 *             if unable to get session information.
	 * 
	 * @see SessionInfo
	 */
	public SessionInfo getSessionInfo() throws SessionException;

	/**
	 * Starts an IP download session using the same session object. Its an
	 * asynchronous API which would get the notification
	 * MSG_NOTIFY_SESSION_STARTED from the interface <CODE>SessionListener</CODE>
	 * 
	 * @param startOption
	 *            option indicating if the session should be started immediately
	 *            or in turn. {@link Session#START_OPTION_START_NOW} or
	 *            {@link Session#START_OPTION_START_IN_TURN}
	 * @throws SessionException
	 *             if unable to start dowloading the session.
	 * 
	 * @see SessionListener
	 */
	public void start(int startOption) throws SessionException;

	/**
	 * This call pauses the session. Its an asynchronous API which would get the
	 * notification MSG_NOTIFY_SESSION_STOPPED from the interface <CODE>SessionListener</CODE>
	 * 
	 * @throws SessionException
	 *             if unable to pause the session.
	 * 
	 * @see SessionListener
	 */

	public void pause() throws SessionException;

	/**
	 * This call stops/destroys the session. Its an asynchronous API which would
	 * get the notification MSG_NOTIFY_SESSION_DESTROYED from the interface
	 * <CODE>SessionListener</CODE>
	 * 
	 * @throws SessionException
	 *             if unable to stop/destroy the session.
	 * 
	 * @see SessionListener
	 */
	public void stop() throws SessionException;

}
//[FEATURE_IP_PDL_END]//
