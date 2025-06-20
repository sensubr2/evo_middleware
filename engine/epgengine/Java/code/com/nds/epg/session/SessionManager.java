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
 *  File Name           :  SessionManager.java
 *  Author              :  Jharana Vasavada
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sushovans  $$Date:   Nov 09 2005 13:46:30  $
 *
 ******************************************************************************/

package com.nds.epg.session;

import com.nds.core.epg.session.SessionManagerImpl;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * <P>
 * The <CODE>SessionManager</CODE> provides the ability to an application to
 * create and manage sessions for progressive download over IP.
 * </P>
 * <P>
 * <CODE>SessionManager</CODE> can be used to create a session using
 * {@link SessionManager#createSession(SessionConfig)}. A <CODE>SessionConfig</CODE>
 * object represents the configurations that can be used to create a session.
 * For details see {@link SessionConfig}.
 * </P>
 * <P>
 * Session Manager can be used to register <CODE>SessionListener</CODE> before
 * creating a session using
 * {@link SessionManager#registerSessionListener(SessionListener)} or
 * {@link SessionManager#registerSessionListener(Session, SessionListener)}. It
 * also provides ability to deregister the SessionListener using
 * {@link SessionManager#deregisterSessionListener(SessionListener)} or
 * {@link SessionManager#deregisterSessionListener(Session, SessionListener)}.
 * <CODE>SessionListener</CODE> notifies user about changes in session states
 * like pending, started, progress, error, completed, destroyed, enabled and
 * disabled. See {@link SessionListener}
 * </P>
 * <P>
 * The list of all active, suspended, queued sessions can be retrieved using
 * {@link SessionManager#getSessionList(SessionFilter)}. <CODE>SessionFilter</CODE>
 * represents the filtering criteria for creating the session list. <CODE>SessionList</CODE>
 * returned is list of all Sessions satisfying the filtering criteria. It
 * supports all list iterator methods. See {@link SessionFilter} and
 * {@link SessionList}.
 * </P>
 * <P>
 * Session Manager can be used to set the PDL settings uisng
 * {@link SessionManager#setPDLSettings(PDLSettings)} and also to get the PDL
 * settings using {@link SessionManager#getPDLSettings()}. <CODE>PDLSettings</CODE>
 * represents the generic settings for Progressive dowload, that apply to all
 * the sessions equally. See {@link PDLSettings}.
 *
 */
public abstract class SessionManager {

	/**
	 * This field is used to specify the PDL playback mode. The playback will be
	 * initiated only on user intervention.
	 */
	public static final int PDL_PLAYBACK_MODE_MANUAL = 0;

	/**
	 * This field is used to specify the PDL playback mode. This mode is enabled
	 * only on buffering popup.
	 */
	public static final int PDL_PLAYBACK_MODE_AUTO = 1;

	/**
	 * This field is used to specify the PDL playback mode. The playback will be
	 * initiate upon recieving the PPC.
	 */
	public static final int PDL_PLAYBACK_MODE_READY_TO_PLAY = 2;

	private static SessionManager instance = null;

	/**
	 * Returns the one and only instance of SessionManager.
	 *
	 * @return SessionManager - the only instance of SessionManager.
	 */
	public static SessionManager getInstance() {
		if (instance == null) {
			instance = new SessionManagerImpl();
		}
		return instance;
	}

	/**
	 * Registers a <CODE>SessionListener</CODE> for handling session events.
	 * Using this method will pass notifications for all active sessions. In
	 * order to register a listener for a specific session, the method
	 * {@link SessionManager#registerSessionListener(Session, SessionListener)}
	 * should be used.
	 *
	 * @param listener -
	 *            SessionListener to be registered.
	 *
	 * @throws InvalidParameterException -
	 *             Unable to register the session
	 */

	public abstract void registerSessionListener(SessionListener sessionListener)
			throws InvalidParameterException;

	/**
	 * Registers a <CODE>SessionListener</CODE> for handling session events.
	 * Notifications passed will be those belonging to the session identified by
	 * the session object passed.
	 *
	 * @param session -
	 *            The session for which the listener is to be registered.
	 *
	 * @param sessionListener -
	 *            The listener object to be registered for notifications.
	 *
	 * @throws InvalidParameterException -
	 *             if null session or listener object is passed.
	 */

	public abstract void registerSessionListener(Session session,
			SessionListener sessionListener) throws InvalidParameterException;

	/**
	 * De-Registers a <CODE>SessionListener</CODE> for handling session
	 * events.
	 *
	 * @param listener -
	 *            SessionListener to be removed.
	 *
	 * @throws InvalidParameterException -
	 *             if null listener object is passed.
	 */

	public abstract void deregisterSessionListener(
			SessionListener sessionListener) throws InvalidParameterException;

	/**
	 * De-Registers a <CODE>SessionListener</CODE> for handling session
	 * events, corresponding to a particular session.
	 *
	 * @param session -
	 *            Session for which the listener is to be de-registered.
	 *
	 * @param sessionListener -
	 *            SessionListener to remove.
	 *
	 * @throws InvalidParameterException -
	 *             if null session or listener object is passed.
	 */
	public abstract void deregisterSessionListener(Session session,
			SessionListener sessionListener) throws InvalidParameterException;

	/**
	 * Returns an instance of a <CODE>Session</CODE> using the same <CODE>SessionConfig</CODE>
	 * object. The session Manager tries to create an IP session using this
	 * <CODE>SessionConfig</CODE> object. If the IP session could be created
	 * successfully, application will be notified of the same using the <CODE>SessionListener</CODE>
	 * object. If the mode is {@link PDLSettings#MODE_MANUAL} then application
	 * should call Session.start() method to start the content download. If the
	 * mode is {@link PDLSettings#MODE_AUTOMATIC} then the start of download
	 * will happen implicitly. NOTE: Before calling this method, the
	 * SessionListener should be registered.
	 *
	 * @param sessionConfig -
	 *            session configuration for the session to be created.
	 *
	 * @return Session - if successfully created a new Session.
	 *
	 * @throws SessionException -
	 *             if session creation fails.
	 *             if session is not initialized.
	 *
	 * @throws InvalidParameterException -
	 *             if null <CODE>SessionConfig</CODE> object is passed. <br>
	 *
	 * @see SessionConfig
	 * @see Session
	 */
	public abstract Session createSession(SessionConfig sessionConfig)
			throws SessionException, InvalidParameterException;

	/**
	 * Get the list of sessions on the basis of session filter passed.
	 *
	 * @param sessionFilter -
	 *            Filter used for filtering the sessions.
	 *
	 * @return SessionList - List of sessions returned after filtering.
	 *
	 * @throws InvalidParameterException -
	 *             if null <CODE>SessionFilter</CODE> object is passed.
	 *
	 * @throws SessionException -
	 *            if unable to create session list.
	 *            if session is not initialized.
	 */
	public abstract SessionList getSessionList(SessionFilter sessionFilter)
			throws InvalidParameterException, SessionException;

	/**
	 * Returns the current PDL settings. These are the settings that apply to
	 * all the sessions i.e., global properties. Session specific properties can
	 * be got using <CODE>SessionConfig</CODE>.
	 *
	 * @return PDLSettings - PDLSettings object representing the current PDL
	 *         settings.
	 *
	 * @throws SessionException -
	 *             When getting the PDL Settings fails.
	 *             If session is not initialized.
	 *
	 * @see PDLSettings - for all the PDL properties.
	 */
	public abstract PDLSettings getPDLSettings() throws SessionException;

	/**
	 * Set the PDL settings as per the specified PDLSettings object passed.
	 * These settings apply to all the sessions. Session specific properties can
	 * be set using <CODE>SessionConfig</CODE>.
	 *
	 * @param settings -
	 *            PDLSettings to be set, applicable to all sessions.
	 *
	 * @throws SessionException -
	 *             If setting the PDL settings fails.
	 *             If session is not initialized.
	 *
	 * @throws InvalidParameterException -
	 *             If null <CODE>PDLSettings</CODE> object is passed.
	 *
	 * @see PDLSettings - for all the PDL properties.</br>
	 */
	public abstract void setPDLSettings(PDLSettings settings)
			throws SessionException, InvalidParameterException;

	/**
	 * Returns the current PDLPlayback settings.
	 *
	 * @return PDLPlaybackSettings,the playback settings will be any of the
	 *         below three values, {@link PDL_PLAYBACK_MODE_MANUAL},
	 *         {@link PDL_PLAYBACK_MODE_AUTO},
	 *         {@link PDL_PLAYBACK_MODE_READY_TO_PLAY}
	 *
	 * @throws PersistentStoreException
	 *             - When getting the PDLPlayback Settings fails.
	 *
	 */
	public abstract int getPDLPlaybackSettings()
			throws PersistentStoreException;

	/**
	 * Set the PDLPlayback settings as per the specified mode passed.
	 *
	 * @param mode
	 *            , the mode may be any of the below 3 values,
	 *            {@link PDL_PLAYBACK_MODE_MANUAL},
	 *            {@link PDL_PLAYBACK_MODE_AUTO},
	 *            {@link PDL_PLAYBACK_MODE_READY_TO_PLAY}
	 *
	 * @throws PersistentStoreException
	 *             - If setting the PDLPlayback settings fails.
	 *
	 * @throws IllegalArgumentException
	 *             - If mode other than AUTO, MANUAL or READY_TO_PLAY is passed
	 *             throws IllegalArgumentException
	 *
	 */
	public abstract void setPDLPlaybackSettings(int mode)
			throws PersistentStoreException;

	/**
	 * Get the session for a given XTVEvent. This API searches for the session
	 * corresponding to the given XTV event Locator (of a PDL event). A valid
	 * session will be returned for queued, suspended and downloading events.
	 * Completely downloaded events and aborted downloads, do not have a
	 * session.
	 *
	 * @param xtvEventLocator -
	 *            locator of the PDL event for which the Session is required.
	 * @return - Session corresponding to given event locator.
	 * @throws SessionException -
	 *             if the session is not found.
	 *             if session is not initialized.
	 *
	 * @throws InvalidParameterException -
	 *             if the xtvEvent locator is null.
	 */
	public abstract Session getSession(XTVEventLocator xtvEventLocator)
			throws SessionException, InvalidParameterException;

	/**
	 * Determine whether the download is currently enabled or not. Returns false
	 * if the downloads have been disabled for some reason. The reason for
	 * disabling can be determined by
	 * {@link PDLSettings#getDownloadDisableReason()}
	 *
	 * @return true if the download is enabled. false if disabled
	 * @throws SessionException
	 *             if unable to get the enabled status.
	 *             if session is not initialized.
	 */
	public abstract boolean isDownloadEnabled() throws SessionException;

	/**
	 * Get the reason for downloads being disabled.
	 *
	 * @return int representing the reason for disabling of download.
	 * @throws SessionException
	 *             if unable to get the disable reason.
	 *             if session is not initialized.
	 *
	 * @see DownloadDisableReason
	 */
	public abstract int getDownloadDisableReason() throws SessionException;


	/**
	 * Get the session manager state. If session Manager is in busy state
	 * session creation will fail.
	 *
	 * @return - TRUE - If Session Manager is busy.
	 *		   - FALSE
	 * @throws SessionException
	 *             If unable to get the session manager state.
	 *             If session is not initialized.
	 */
	 public abstract boolean isBusy() throws SessionException;

	/**
	 * Suspends the PDL download sessions. On calling this method, all the PDL
	 * downloads would be stopped and the disable reason is set to
	 * {@link DownloadDisableReason#USER_REQUESTED}. If the downloads are
	 * already disabled due to smart card not ready or network unavailable etc.,
	 * disable reason will be overwritten to USER_REQUESTED as user preference
	 * will be given priority over system disable reason.
	 *
	 * @throws SessionException
	 *             If PDL download sessions couldn't be stopped.
	 *             If session is not initialized.
	 */
	public abstract void suspendDownloadSessions() throws SessionException;

	/**
	 * Resumes the PDL download sessions. Before starting the downloads,
	 * resources like smart card, network connectivity, XTV entitilement
	 * availablibility will be checked. If resources are available, downloads
	 * are started or else disable reason would be set appropriately.
	 *
	 * @throws SessionException
	 *             If PDL download sessions couldn't be started.
	 *             If session is not initialized.
	 * @see DownloadDisableReason
	 */
	public abstract void resumeDownloadSessions() throws SessionException;
}

//[FEATURE_IP_PDL_END]//
