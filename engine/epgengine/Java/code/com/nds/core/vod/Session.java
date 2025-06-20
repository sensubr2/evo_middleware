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
 *  File Name           :  Session.java
 *  Author              :  Debashish Chatterjee
 *
 ******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.1  $$Author:   nishanthcv  $$Date:   Apr 25 2007 21:10:28  $
 *
 ******************************************************************************/

package com.nds.core.vod;


/**
 * <P>The <CODE>Session</CODE> class provides the ability to an
 * interactive application to create a session for streaming over IP by a VOD server.
 * For creating a session the applicatoin needs to supply the asset object obtained
 * from the catalog interface.
 * </P>

 * <P>
 *  Please note that Successful creation of a <CODE> Session </CODE> object does not mean that
 *  a session has been really created with the server. Creation of a session is an asyhnchronous
 *  activity and is notified via the <CODE>sessionCreated()</CODE> method of the
 *  <CODE>SessionListener</CODE> object registered by the application.
 *  The application should attempt to tune to the stream ONLY when the method <CODE>sessionCreated()</CODE>
 *  of the listener registered has been invoked.
 * </P>
 * 
 * For more information see {@link com.nds.core.vod.SessionListener}
 * & {@link com.nds.core.vod.Asset} & {@link com.nds.core.vod.Stream}.
 * </br> </br> </br>
 * Code Example: </br>
 *     Catalogue cat; </br>
 *     int index = 0; </br>
 * </br>
 *      try </br>
 *      { </br>
 *          // Create a new catalogue object </br>
 *          cat = new Catalogue(10,                         // 10 entries </br>
 *                              12345,                      // Bouquet ID </br>
 *                              null,                       // No match </br>
 *                             Catalogue.CAT_DIR_UP,       // Search up </br>
 *                              FILTER_FLAG_NONE,           // Flags </br>
 *                              0x14)                       // Comedy </br>
 * </br>
 *      } </br>
 *      catch(VODException e) </br>
 *      { </br>
 *      } </br>
 *  ... </br>
 * </br>
 *  public boolean keyDown(java.awt.Event ev, int keycode) </br>
 *  { </br>
 *      case STBEvent.CHANNEL_UP: </br>
 *          if(index > 0) </br>
 *              index--; </br>
 *          break; </br>
 * </br>
 *      case STBEvent.CHANNEL_DOWN: </br>
 *          if(index < (cat.getNumberOfEntries()-1)) </br>
 *              index++; </br>
 *          break; </br>
 *      case STBEvent.SELECT: </br>
 *          try{ </br>
 *          // Get Asset list </br>
 *          Asset[] assetList = cat.toArray(); </br>
 * </br>
 *          // Create Session </br>
 *          Session session = new Session(assetList[index]); </br>
 *          } </br>
 *          catch(VODException e){...} </br>
 * </br>
 *      default: </br>
 *          break; </br>
 *  } </br>
 * </br>
 * ... </br>
 * 
 */

public class Session {
	// /////////////////////////////
	// // private members ///////
	// /////////////////////////////
	private Asset assetObj = null;
	protected boolean sessionActive = false;

	/*
	 * NOTE: THESE CONSTANTS NEEDS TO HAVE THE SAME VALUE AS IN
	 * W:\iengine\mchai\code\com\nds\core\vod\session.c
	 */
	private static final int MSG_SESSION_CREATE_SUCCESS = 1;
	private static final int MSG_SESSION_CREATE_FAILURE = 2;
	private static final int MSG_SESSION_DESTROY_SUCCESS = 3;
	private static final int MSG_SESSION_DESTROY_FAILURE = 4;
	/* Below constant is used to get the server status from native callback */
	private static final int MSG_SESSION_SERVER_STATUS = 5;
	/*
	 * Added for VOD2 scenario. Types of players. This will inform native to
	 * create the specified session type. These values are in synch with the
	 * CORE enum PLAYER_TYPE @ apiplay.h
	 */
	private static final int SESSION_PARAM_TYPE_IP = 0;
	private static final int SESSION_PARAM_TYPE_CABLE = 1;

	/* event handler object registered with native */
	protected SessionEventHandler sessionListenerObj = null;

	// /////////////////////////////////
	// // private native methods ///////
	// /////////////////////////////////

	/** returns a +ve the session handle if succesful */
	private native int createSession(Object callBackObj, Asset asset); // asynchronous
																		// call

	private native int destroySession(); // asynchronous call

	private native int createSessionForAssetWithURL(Object callBackObj,
			Asset asset);

	// VOD2 scenario - asynchronous call
	private native int vod2createSession(Object callBackObj, Asset asset,
			SessionParameters sessionParam, int sessionParamType);

	private native void natGetServerPingStatus(Object serverStatusObj);

	private native void natvod2SessionFinalizer();

	// ////////////////////////////////////////////////////////////////////////////////
	// /////////////////////// Public methods
	// //////////////////////////////////////
	// ////////////////////////////////////////////////////////////////////////////////

	/**
	 * Constructor Creates a new session object. startSession() should be called
	 * to actually create a session with the server.
	 */
	public Session() {
		/* Create an instance of the event handler object */
		sessionListenerObj = new SessionEventHandler();

	}

	/**
	 * Constructor Creates a new session associated with the specified asset.
	 * Once the session is created successfully with the Server the
	 * sessionCreated() method of the listener will be invoked. If the session
	 * could not be created, the error would be notified by a call to
	 * sessionError() of the listener.
	 * 
	 * SessionListener to be invoked
	 * 
	 * @param asset
	 *            asset object of the VOD program for which the session is
	 *            created
	 * @param listener
	 *            listener object which will be notified about the session
	 *            status changes. The listener will automatically be installed
	 *            for this object. So there is no need to invoked addListener()
	 *            explicitly.
	 */
	public Session(Asset asset, SessionListener listener) throws VODException {

		/*
		 * first call the constructor with no argument for creation of
		 * SessionHandler
		 */
		this();

		addSessionListener(listener);

		/* now start the session */
		startSession(asset);

	}

	/**
	 * Creates a new session using the same session object. Only one VOD session
	 * can be active at any one time. Calling this method whilst there is
	 * already an active session will stop playback of that session. A
	 * successful call to this method will cause the sessionCreated() method of
	 * the installed SessionListener to be invoked. If the session could not be
	 * created, the error would be notified by a call to sessionError() of the
	 * listener.
	 * 
	 * @param asset
	 *            asset object of the VOD program for which the session is
	 *            created
	 */
	public void startSession(Asset asset) throws VODException {
		int errorCode;
		int urlType;

		if (sessionActive) {
			// if there is already an active session then first stop that one
			stopSession();
		}

		// store the assetObj so that it doesn't get de-referenced until this
		// session object is in use.
		assetObj = asset;
		urlType = assetObj.getURLType();
		if (urlType == Asset.URL_TYPE_RTSP) {
			// System.out.println("createSessionForAssetWithURL");
			errorCode = createSessionForAssetWithURL(sessionListenerObj,
					assetObj);
		} else {
			// now create a new session with native
			errorCode = createSession(sessionListenerObj, assetObj);
		}

		if (errorCode != 0) {
			throw new VODException(errorCode, "Error creating session");
		}

	}

	// added for VOD2 scenario
	/**
	 * Creates a new session using the same session object. Only one VOD session
	 * can be active at any one time. Calling this method whilst there is
	 * already an active session will stop playback of that session. A
	 * successful call to this method will cause the sessionCreated() method of
	 * the installed SessionListener to be invoked. If the session could not be
	 * created, the error would be notified by a call to sessionError() of the
	 * listener.
	 * 
	 * @param asset
	 *            Asset object of the VOD program for which the session is
	 *            created
	 * @throws IllegalArgumentException
	 *             If the asset is not IP Asset the this exception will be
	 *             thrown.
	 */
	public void startSession(Asset asset, SessionParameters sessionParam)
			throws VODException {
		int errorCode = -1;

		if (sessionActive) {
			throw new VODException(errorCode,
					"Error in session creation - ACTIVE session exists already");
		}

		if ((asset != null) && (sessionParam != null)) {

			if (sessionParam instanceof CableSessionParam) {
				errorCode = vod2createSession(sessionListenerObj, asset,
						sessionParam, SESSION_PARAM_TYPE_CABLE);
			} else if (sessionParam instanceof IPSessionParam) {
				errorCode = vod2createSession(sessionListenerObj, asset,
						sessionParam, SESSION_PARAM_TYPE_IP);
			} else {
				throw new IllegalArgumentException(
						"unknown SessionParameters type");
			}

			if (errorCode != 0) {
				throw new VODException(errorCode, "Error creating session");
			}
		} else {

			if (sessionParam == null) {
				throw new IllegalArgumentException(
						"SessionParameters Object is NULL");
			} else {
				throw new IllegalArgumentException("Asset Object is NULL");
			}
		}
	}

	/**
	 * Stops the currently active session. A successful call to this method will
	 * cause the sessionStopped() method of the installed SessionListener to be
	 * invoked.
	 */
	public void stopSession() throws VODException {
		final int errorCode = destroySession(); // asynchronous. Wait on the
												// listener for getting the
												// result

		if (errorCode != 0) {
			throw new VODException(errorCode, "Error destroying session");
		}

	}

	/**
	 * Tunes to the VOD stream that is being used by the active session - should
	 * be called ONLY after the session has been created. Successful creation of
	 * a session is indicated by a call to sessionCreated() method of the
	 * installed SessionListener.
	 * 
	 * 
	 * @param startPlaying
	 *            - If set to true, the asset will start playing immediately
	 *            after a successful tune. Otherwise, the play() method of the
	 *            Stream object returned can be used for playing at a later
	 *            point of time.
	 * @return A <CODE>Stream</CODE> object which is associated with the
	 *         session. This can be used later for controlling the stream
	 */
	public Stream tune(boolean startPlaying) throws VODException {
		final Stream newStream = new Stream(this);

		if (startPlaying) {
			// start playing the stream at normal speed from the current
			// position
			newStream.play(1, 1);
		}

		return newStream;
	}

	/**
	 * Installs a SessionListener for handling VOD stream events.
	 * 
	 * @param listener
	 *            - SessionListener to install
	 */
	public void addSessionListener(SessionListener listener) {
		sessionListenerObj.addListener(listener);
	}

	/**
	 * Removes a SessionListener for handling VOD stream events.
	 * 
	 * @param listener
	 *            - SessionListener to remove.
	 */
	public void removeSessionListener(SessionListener listener) {
		sessionListenerObj.removeListener(listener);
	}

	// ////////////////////////////////////////////////////////////////////////////////
	// /////////////////////// private methods
	// //////////////////////////////////////
	// ////////////////////////////////////////////////////////////////////////////////
	private void notifyEvent(int msg, int groupErrorCode,
			SessionListener listenerObj) {
		SessionEvent sessionEvent;

		switch (msg) {
		case MSG_SESSION_CREATE_SUCCESS:
			sessionEvent = new SessionEvent(this,
					SessionEvent.SESSION_CREATE_SUCESS);
			listenerObj.sessionCreated(sessionEvent);
			sessionActive = true;
			break;

		case MSG_SESSION_CREATE_FAILURE:
			sessionEvent = new SessionEvent(this, groupErrorCode,
					SessionEvent.SESSION_ERROR_CREATE_FAILED);
			listenerObj.sessionError(sessionEvent);
			break;

		case MSG_SESSION_DESTROY_SUCCESS:
			sessionEvent = new SessionEvent(this,
					SessionEvent.SESSION_DESTROY_SUCESS);
			listenerObj.sessionEnded(sessionEvent);
			assetObj = null;
			sessionActive = false;
			break;

		case MSG_SESSION_DESTROY_FAILURE:
			sessionEvent = new SessionEvent(this, groupErrorCode,
					SessionEvent.SESSION_ERROR_DESTROY_FAILED);
			listenerObj.sessionError(sessionEvent);
			break;

		case MSG_SESSION_SERVER_STATUS:
			final ServerStatus serverStatus = new ServerStatus();
			natGetServerPingStatus(serverStatus);
			listenerObj.serverStatus(serverStatus);
			break;

		default:
			break;

		}
	}

	// ////////////////////////////////////////////////////////////////////////////////
	// /////////////////////// Inner classes
	// //////////////////////////////////////////
	// ////////////////////////////////////////////////////////////////////////////////

	/*
	 * EventHandler sub-class. An object of this will be used for handling
	 * notifications from the native
	 */
	private class SessionEventHandler {
		// needs to be a Vector when multiple listeners are to be supported
		protected SessionListener sessionListener = null;

		/*
		 * the Handler functions invoked from native - by magic. This should be
		 * the first function
		 */
		private void sessionNotification(int message, int code) {
			// System.out.println("Session$SessionEventHandler:: sessionNotification() invoked: msg = "+message+" errorcode = "+code);
			if (sessionListener != null) {
				/* ask the super class to notify to the session listener */
				notifyEvent(message, code, sessionListener);
			}
		}

		protected void addListener(SessionListener listener) {
			if (listener != null) {
				sessionListener = listener;
			}

		}

		protected boolean removeListener(SessionListener listener) {
			if (listener.equals(sessionListener)) {
				sessionListener = null;
				return true;
			} else {
				return false;
			}

		}

		/* required so that the listener can be invoked from the native */
		SessionEventHandler() {
			/* Default constructor */
		}
	}

	protected void finalize() {
		natvod2SessionFinalizer();
	}
}

/****************************************************************************
 ********************* END OF Flle ******************************************
 ****************************************************************************/
