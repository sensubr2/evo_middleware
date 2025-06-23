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
 *  Task/Module Name    :  SessionManager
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

package com.nds.core.epg.session;

import java.util.Vector;

import com.nds.core.util.AbstractListener;
import com.nds.core.util.AbstractListenerUtil;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.JNI;
import com.nds.epg.session.PDLSettings;
import com.nds.epg.session.Session;
import com.nds.epg.session.SessionConfig;
import com.nds.epg.session.SessionException;
import com.nds.epg.session.SessionFilter;
import com.nds.epg.session.SessionList;
import com.nds.epg.session.SessionListener;
import com.nds.epg.session.SessionManager;
import com.nds.epg.session.SessionStatus;
import com.nds.epg.xtvsi.XTVEventLocator;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * <P>
 * The <CODE>SessionManager</CODE> class provides the ability to an
 * interactive application to create and manage sessions for downloading or
 * streaming content over IP.
 * </P>
 *
 * For more information see {@link com.nds.core.ip.SessionImpl}&
 * {@link com.nds.core.ipSessionListener} & {@link com.nds.core.ipSessionInfo} &
 * {@link com.nds.core.epg.Stream}. </br> </br> </br> Code Example: to be
 * updated</br> ... </br>
 *
 */

public class SessionManagerImpl extends SessionManager {

	/**
	 * Handler for Session state change.
	 */
	private SessionStatusHandler sessionStatusHandler = null;

	/**
	 * private internal class for session status event.
	 */
	private class SessionStatusHandler {

		/**
		 * Vector for Session Status listener.
		 */
		private Vector notifySessionStatusListenerList = null;

		/**
		 * Variable that maintains the state of the handler.
		 */
		private int handlerState = AbstractListenerUtil.STATE_INACTIVE;

		/* call back method for the native layer */
		public void event(final int sessionID, final int sessionStatus, final int xtvProgramID, final int dataParam1, final int dataParam2,
		                  final int dataParam3, final int dataParam4) {

			Session session;
			SessionStatus sessionStatusObj;

			handlerState = AbstractListenerUtil.STATE_ACTIVE;

			for (int i = 0; i < notifySessionStatusListenerList.size(); i++) {

				final AbstractListener abListener = (AbstractListener) notifySessionStatusListenerList
						.elementAt(i);

				final SessionListenerListItem item = (SessionListenerListItem) abListener.getListener();
				boolean notify = false;

				if (item.size() == 0) {
					notify = true;
					try {
						session = new SessionImpl(sessionID);
					} catch (InvalidParameterException e) {
						session = null;
					}
				} else if ((session = item.getSession(sessionID)) != null) {
					notify = true;
				}

				if ((notify == true) && (abListener.getState() == AbstractListener.STATE_ALIVE)) {
					sessionStatusObj = new SessionStatusImpl(xtvProgramID,
							sessionStatus, dataParam1, dataParam2, dataParam3, dataParam4);
					item.getSessionListener().sessionStatusChanged(session,
							sessionStatusObj);
				}
			}

			if (handlerState == AbstractListenerUtil.STATE_DIRTY) {
				AbstractListenerUtil.synchronize(notifySessionStatusListenerList);

				if (notifySessionStatusListenerList.size() == 0) {
					natSetSessionStatusCallback(null);
				}
			}

			handlerState = AbstractListenerUtil.STATE_INACTIVE;
		}

		/**
		 * Default constructor.
		 *
		 */
		public SessionStatusHandler() {
			notifySessionStatusListenerList = new Vector(0, 5);
		}

		private SessionListenerListItem getRegisteredListenerItem(
				final SessionListener appListener) {
			SessionListener listener = null;
			SessionListenerListItem item = null;

			for (int i = 0; i < notifySessionStatusListenerList.size(); i++) {
				final AbstractListener abListener = (AbstractListener) notifySessionStatusListenerList
						.elementAt(i);

				item = (SessionListenerListItem) abListener.getListener();
				listener = item.getSessionListener();

				if (appListener.equals(listener)) {
					break;
				} else {
					item = null;
				}
			}
			return item;
		}

		/*
		 * Method to register the listener for handling Session status events.
		 */
		public SessionListenerListItem addSessionStatusListener(
				final SessionListener listener) {
			SessionListenerListItem item = getRegisteredListenerItem(listener);

			if (item == null) {
				item = new SessionListenerListItem(listener);
				addListItem(item);
			}
			return item;
		}

		/*
		 * Method to de-register the listener for handling Session status
		 * events.
		 */
		public SessionListenerListItem removeSessionStatusListener(
				final SessionListener listener) {
			final SessionListenerListItem item = getRegisteredListenerItem(listener);

			if (item != null) {
				removeListItem(item);
			}
			return item;
		}

		/*
		 * Method to register the listener for handling Session status events
		 * for a given session.
		 */
		public void addSessionStatusListener(final Session session,
				final SessionListener listener) {
			final SessionListenerListItem item = addSessionStatusListener(listener);
			if ((item != null) && (session != null)
					&& (item.contains(session) == false)) {
				item.addElement(session);
			}
		}

		public void removeSessionStatusListener(final Session session,
				final SessionListener listener) {
			final SessionListenerListItem item = getRegisteredListenerItem(listener);
			if (item != null && session != null) {
				final boolean removed = item.removeElement(session);

				/* Is this step required? If yes, both checks?? */
				if ((removed == true) && (item.size() == 0)) {
					removeListItem(item);
				}
			}
		}

		private void addListItem(final SessionListenerListItem item) {
			AbstractListener abstractListenerObj = null;

			if (notifySessionStatusListenerList.size() == 0) {
				natSetSessionStatusCallback(sessionStatusHandler);
			}
			if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
					|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
				// If a listener is added in same notification callback contest
				// mark the sate as STATE_TO_ADD
				abstractListenerObj = new AbstractListener(item,
						AbstractListener.STATE_TO_ADD);
				this.handlerState = AbstractListenerUtil.STATE_DIRTY;
			} else {
				abstractListenerObj = new AbstractListener(item,
						AbstractListener.STATE_ALIVE);
			}
			notifySessionStatusListenerList.addElement(abstractListenerObj);
		}

		private void removeListItem(final SessionListenerListItem item) {

			if (notifySessionStatusListenerList.size() > 0) {
				final AbstractListener obj = AbstractListenerUtil
						.getAbstractListener(notifySessionStatusListenerList,
								item);
				if (obj != null) {
					if ((this.handlerState == AbstractListenerUtil.STATE_ACTIVE)
							|| (this.handlerState == AbstractListenerUtil.STATE_DIRTY)) {
					// If a should not be removed in same notification
					// callback contest. It will be removed only after the
					// notification is over
					obj.setState(AbstractListener.STATE_TO_REMOVE);
					this.handlerState = AbstractListenerUtil.STATE_DIRTY;
					} else {
						// remove listener object from the list of listeners
						// registered
						notifySessionStatusListenerList.removeElement(obj);
					}
				}

				if (notifySessionStatusListenerList.size() == 0) {
					natSetSessionStatusCallback(null);
				}
			}
		}
	}

	/**
	 * Session Listener mechanism allows listeners to be registered for specific
	 * sessions. To allow this, each registered listener requires a list of
	 * sessions to be maintained. <CODE>SessionListenerListItem</CODE>
	 * provides the required data structure for this purpose.
	 *
	 */
	class SessionListenerListItem extends Vector {

		private SessionListener listener;

		public SessionListenerListItem(final SessionListener listener) {
			if (listener != null) {
				this.listener = listener;
			}
		}

		public SessionListener getSessionListener() {
			return listener;
		}

		public Session getSession(final int sessionID) {

			SessionImpl session = null;
			for (int index = 0; index < size(); index++) {
				session = (SessionImpl) elementAt(index);
				if (sessionID == session.getSessionID()) {
					break;
				} else {
					session = null;
				}
			}
			return session;
		}

	}

	/**
	 * Constructor Creates a new SessionStatusHandler object.
	 */
	public SessionManagerImpl() {
		if (sessionStatusHandler == null) {
			sessionStatusHandler = new SessionStatusHandler();
		}
	}

	/**
	 * Installs a SessionListener for handling session events. Using this method
	 * will pass notifications for all active sessions. In order to register a
	 * listener for a specific session, the method public void
	 * registerSessionListener(SessionListener sessionlistener, int sessionID)
	 * should be used.
	 *
	 * @param listener -
	 *            SessionListener to install
	 */

	public void registerSessionListener(final SessionListener listener)
			throws InvalidParameterException {

		if (listener == null) {
			throw new InvalidParameterException(0,
					"Session Listener to be registered cannot be null");
		}
		sessionStatusHandler.addSessionStatusListener(listener);
	}

	/**
	 * Removes a SessionListener for handling session events.
	 *
	 * @param listener -
	 *            SessionListener to remove.
	 */

	public void deregisterSessionListener(final SessionListener listener)
			throws InvalidParameterException {

		if (listener == null) {
			throw new InvalidParameterException(0,
					"Session Listener to be de-registered cannot be null");
		}
		sessionStatusHandler.removeSessionStatusListener(listener);
	}

	/**
	 * Installs a SessionListener for handling session events. Notifications
	 * passed will be those belonging to the session identified by the
	 * sessionID.
	 *
	 * @param sessionID -
	 *            ID of the Session for which event notifications are required.
	 * @param listener -
	 *            SessionListener to install
	 */

	public void registerSessionListener(final Session session,
			final SessionListener listener) throws InvalidParameterException {
		if (listener == null || session == null) {
			throw new InvalidParameterException(0,
					"Session Listener to be registered cannot be null");
		}
		sessionStatusHandler.addSessionStatusListener(session, listener);
	}

	/**
	 * Removes a SessionListener for handling session events.
	 *
	 * @param SessionListener -
	 *            SessionListener to remove.
	 * @param SessionObj
	 *            Session to remove.
	 */
	public void deregisterSessionListener(final Session session,
			final SessionListener listener) throws InvalidParameterException {
		if (listener == null || session == null) {
			throw new InvalidParameterException(0,
					"Session Listener to be deregistered cannot be null");
		}
		sessionStatusHandler.removeSessionStatusListener(session, listener);
	}

	/**
	 * Returns an instance of a Session using the same SessionInfo object. The
	 * session Manager tries to create an IP session using this Session object.
	 * If the IP session could be created successfully, application will be
	 * notified of the same using the SessionListener object. Application can
	 * then call Session.start() method to start the content download/streaming.
	 * NOTE: Before calling this method, the SessionListener should be
	 * registered.
	 *
	 * @param SessionConfigImpl
	 *            A sessionInfo object for providing info about the sessions.
	 */
	public Session createSession(final SessionConfig sessionConfig)
			throws SessionException, InvalidParameterException {

		if (getSessionInitStatus() != true) {
			throw new SessionException(SessionException.SESSION_FAILED);
		}
		return new SessionImpl(sessionConfig);
	}

	/**
	 * gets all the sessions corresponding to given sessionFilter
	 *
	 * @param sessionFilter
	 * @return
	 * @throws InvalidParameterException
	 */
	public SessionList getSessionList(final SessionFilter sessionFilter)
			throws InvalidParameterException, SessionException {

		if (getSessionInitStatus() != true) {
			throw new SessionException(SessionException.SESSION_FAILED);
		}
		return new SessionListImpl(sessionFilter);
	}

	public PDLSettings getPDLSettings() throws SessionException {

		if (getSessionInitStatus() != true) {
			throw new SessionException(SessionException.SESSION_FAILED);
		}

		final PDLSettingsImpl pdlSettings = new PDLSettingsImpl();
		final int status = natGetPDLSettings(pdlSettings);

		if (status == JNI.ERROR) {
			throw new SessionException(SessionException.SESSION_ERR,
					"Failed to get PDL Settings");
		}
		return pdlSettings;

	}

	public void setPDLSettings(final PDLSettings settings) throws SessionException,
			InvalidParameterException {

		if (getSessionInitStatus() != true) {
			throw new SessionException(SessionException.SESSION_FAILED);
		}

		if (settings == null) {
			throw new InvalidParameterException(0);
		}

		final int commitMask = ((PDLSettingsImpl) settings).getCommitMask();

		if(commitMask != ((PDLSettingsImpl) settings).COMMIT_NONE_MASK) {
			if (natSetPDLSettings(settings) != JNI.OK) {
				throw new SessionException(0);
			}
			//Explicity clear the commit mask after the store is done
			((PDLSettingsImpl) settings).clearCommitMask();
		}
	}

	public int getPDLPlaybackSettings() throws PersistentStoreException {

		final int mode = natGetPDLPlaybackSettings();

		if (mode == JNI.ERROR) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_GET_FAILED);
		}
		return mode;
	}

	public void setPDLPlaybackSettings(final int mode)
			throws PersistentStoreException {

		if ((mode < PDL_PLAYBACK_MODE_MANUAL)
				|| (mode > PDL_PLAYBACK_MODE_READY_TO_PLAY)) {
			throw new IllegalArgumentException();
		}

		if (natSetPDLPlaybackSettings(mode) != JNI.OK) {
			throw new PersistentStoreException(
					PersistentStoreException.NVRAM_SET_FAILED);
		}
	}

	public Session getSession(final XTVEventLocator xtvEventLocator)
			throws SessionException, InvalidParameterException {

		if (getSessionInitStatus() != true) {
			throw new SessionException(SessionException.SESSION_FAILED);
		}

		if (xtvEventLocator == null) {
			throw new InvalidParameterException(0,
					"XTV event Locator for the sesion cannot be null");
		}
		final int sessionID = natGetSessionID(xtvEventLocator);
		if (sessionID == JNI.ERROR) {
			throw new SessionException(SessionException.SESSION_NOT_FOUND);
		}
		return new SessionImpl(sessionID);
	}

	public int getDownloadDisableReason() throws SessionException {

		if (getSessionInitStatus() != true) {
			throw new SessionException(SessionException.SESSION_FAILED);
		}

		final int reason = natGetDownloadDisableReason();

		if (reason == JNI.ERROR) {
			throw new SessionException(SessionException.SESSION_ERR);
		}
		return reason;
	}

	public boolean isDownloadEnabled() throws SessionException {

		if (getSessionInitStatus() != true) {
			throw new SessionException(SessionException.SESSION_FAILED);
		}

		boolean isEnabled = false;
		final int enabled = natIsDownloadEnabled();

		if (enabled == JNI.ERROR) {
			throw new SessionException(SessionException.SESSION_ERR);
		}
		if (enabled == JNI.TRUE) {
			isEnabled = true;
		}

		return isEnabled;
	}

    /**
     * This method returns the busy status of MSP.
     */
    public boolean isBusy()throws SessionException {

		if (getSessionInitStatus() != true) {
			throw new SessionException(SessionException.SESSION_FAILED);
		}

		final Integer sessionManagerState = new Integer(0);
        boolean state = false;

        if(natGetSessionManagerState(sessionManagerState)!= JNI.OK)
        {
            throw new SessionException(SessionException.SESSION_ERR);
        }

        if (sessionManagerState.intValue() == JNI.TRUE){
            state = true;
        }

        return state;
    }

	public void suspendDownloadSessions() throws SessionException {

		if (getSessionInitStatus() != true) {
			throw new SessionException(SessionException.SESSION_FAILED);
		}

		if (natEnableDownloadSessions(false) != JNI.OK) {
			throw new SessionException(SessionException.SESSION_SUSPEND_FAILED);
		}
	}

	public void resumeDownloadSessions() throws SessionException {

		if (getSessionInitStatus() != true) {
			throw new SessionException(SessionException.SESSION_FAILED);
		}

		if (natEnableDownloadSessions(true) != JNI.OK) {
			throw new SessionException(SessionException.SESSION_RESUME_FAILED);
		}
	}

	/**
	 * This method returns the status of msp registration.
	 */
	private boolean getSessionInitStatus(){
		return natGetMSPSessionInitStatus();
	}

	private static native int natIsDownloadEnabled();

	private static native int natGetDownloadDisableReason();

	private native static int natSetPDLSettings(PDLSettings settings);

	private native static void natSetSessionStatusCallback(
			SessionStatusHandler handler);

	private native static int natGetPDLSettings(PDLSettingsImpl impl);

	private native static int natGetSessionID(XTVEventLocator xtvEventLocator);

	private static native int natGetSessionManagerState(Integer sessionManagerState);

	private static native int natEnableDownloadSessions(boolean enable);

	private static native boolean natGetMSPSessionInitStatus();

	private native static int natSetPDLPlaybackSettings(int mode);

	private native static int natGetPDLPlaybackSettings();

}
//[FEATURE_IP_PDL_END]//

