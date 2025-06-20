/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.core.media									*
 *  File Name           :  Session.java                     					*
 *  Author              :  Vijay Prakash  	                                    *
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :                 										*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification                      										*
 *  -------------------------------------------------------                    	*
 *  $Revision:   1.0  $$Author:   vijayp  $$Date:     						$ 	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.core.media;

/**
 * <P>
 * The <CODE>Session</CODE> class provides the ability to an interactive
 * application to create a session for streaming over HTTP. For creating a
 * session the applicatoin needs to supply the asset object obtained from the
 * catalog interface.
 * </P>
 * 
 * <P>
 * Please note that Successful creation of a <CODE> Session </CODE> object does
 * not mean that a session has been really created with the server. Creation of
 * a session is an asyhnchronous activity and is notified via the <CODE>sessionCreated()</CODE>
 * method of the <CODE>SessionListener</CODE> object registered by the
 * application. The application should attempt to tune to the stream ONLY when
 * the method <CODE>sessionCreated()</CODE> of the listener registered has
 * been invoked.
 * </P>
 */

public class Session {
	private Asset assetObj = null;

	protected boolean sessionActive = false;

	/*
	 * NOTE: THESE CONSTANTS NEEDS TO HAVE THE SAME VALUE AS IN
	 * EpgEngine\Native\code\com\nds\core\vod\vod.h
	 */
	private static final int MSG_SESSION_CREATE_SUCCESS = 1;

	private static final int MSG_SESSION_CREATE_FAILURE = 2;

	private static final int MSG_SESSION_DESTROY_SUCCESS = 3;

	private static final int MSG_SESSION_DESTROY_FAILURE = 4;

	private static final int DLNA_ASSET = 1;

	private static final int MEDIA_ASSET = 2;

	/* event handler object registered with native */
	protected SessionEventHandler sessionListenerObj = null;

	/* ***************** private native methods ***************** */
	private native int createSession(Object callBackObj, Asset asset, 
									SessionParameters sessionParam, int asset_type);

	private native int natUpdateSessionWithAsset(Asset asset);


	private native int destroySession();

	private native void natmediaSessionFinalizer();

	/* ***************** Public methods ***************** */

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
	 *            asset object of the the Media content for which the session is
	 *            created
	 * @param listener
	 *            listener object which will be notified about the session
	 *            status changes. The listener will automatically be installed
	 *            for this object. So there is no need to invoked addListener()
	 *            explicitly.
	 */
	public Session(Asset asset, SessionListener listener) throws MediaException {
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
	 * @deprecated
	 * Creates a new session using the same session object. Only one session can
	 * be active at any one time. Calling this method while there is already an
	 * active session will stop playback of that session. A successful call to
	 * this method will cause the sessionCreated() method of the installed
	 * SessionListener to be invoked. If the session could not be created, the
	 * error would be notified by a call to sessionError() of the listener.
	 * 
	 * @param asset
	 *            Asset object of the Media content for which the session is
	 *            created.
	 */
	public void startSession(Asset asset) throws MediaException {
		final HTTPSessionParameters sessionParam = new HTTPSessionParameters();
		startSession(asset, sessionParam);
	}

	/**
	 * Creates a new session using the same session object. Only one session can
	 * be active at any one time. Calling this method while there is already an
	 * active session will stop playback of that session. A successful call to
	 * this method will cause the sessionCreated() method of the installed
	 * SessionListener to be invoked. If the session could not be created, the
	 * error would be notified by a call to sessionError() of the listener.
	 * 
	 * @param asset
	 *            Asset object of the Media content for which the session is
	 *            created.
	 * @param sessionParam
	 *            Session Parameters for the current Media session. Application 
	 *            can pass {@link HTTPSessionParameters} for HTTP playback.
	 *
	 * @throws MediaException
	 *            If session could not be started with the given parameters.
	 */
	public void startSession(Asset asset, SessionParameters sessionParam) throws MediaException {
		int errorCode;
		int assetType;

		if (sessionActive) {
			// if there is already an active session then first stop that one
			stopSession();
		}

		/*
		 * store the assetObj so that it doesn't get de-referenced until this
		 * session object is in use.
		 */
		assetObj = asset;
		// now create a new session with native according to the asset type object
		if(asset instanceof MediaAsset){
			assetType = MEDIA_ASSET;
		}else{
			assetType = DLNA_ASSET;
		}
		errorCode = createSession(sessionListenerObj, assetObj, sessionParam, assetType);

		if (errorCode != 0) {
			throw new MediaException(errorCode);
		}

	}
    
	/**
	 * Stops the currently active session. A successful call to this method will
	 * cause the sessionEnded() method of the installed SessionListener to be
	 * invoked.
	 * 
	 * @throws MediaException
	 */
	public void stopSession() throws MediaException {
		final int errorCode = destroySession(); // asynchronous. Wait on the
		// listener for getting the result

		if (errorCode != 0) {
			throw new MediaException(errorCode, "Error destroying session");
		}
	}

	/**
	 * Tunes to the stream that is being used by the active session - should be
	 * called ONLY after the session has been created. Successful creation of a
	 * session is indicated by a call to sessionCreated() method of the
	 * installed SessionListener.
	 * 
	 * 
	 * @param startPlaying -
	 *            If set to true, the asset will start playing immediately after
	 *            a successful tune. Otherwise, the play() method of the Stream
	 *            object returned can be used for playing at a later point of
	 *            time.
	 * @return A <CODE>Stream</CODE> object which is associated with the
	 *         session. This can be used later for controlling the stream.
	 */
	public Stream tune(boolean startPlaying) throws MediaException {
		Stream newStream = null;
		try {
			newStream = new Stream(this);
		} catch (MediaException e) {
			e.printStackTrace();
		}

		if (startPlaying) {
			// start playing the stream at normal speed from the current
			// position
			try {
				newStream.play(1, 1);
			} catch (MediaException e) {
				e.printStackTrace();
			}
		}

		return newStream;
	}

	/**
	 * Updates the asset in the current active session - can be used for 
	 * loopback of audio/video files. So if 1 audio/video file has ended, 
	 * stop the stream first, at modeChanged() notification with mode as
	 * STREAM_MODE_STOPPED. invoke this API with new mediaAsset
	 * NOTE:1. currently only Audio or Video files can be played in a session
	 * i.e. if session is created for audio file, do not play video file
	 * in the same session.
	 * 2. This API works only for MediaAsset as of now.
	 *
	 * @param assset -	mediaAsset to be updated and played in the
	 *						existing session
	 * @param startPlaying -
	 *            If set to true, the asset will start playing immediately after
	 *            a successful tune. Otherwise, the play() method of the Stream
	 *            object returned can be used for playing at a later point of
	 *            time.
	 * @return A <CODE>Stream</CODE> object which is associated with the
	 *         session. This can be used later for controlling the stream.
	 */
    public Stream tune(Asset asset, boolean startPlaying) throws MediaException {
        Stream newStream = null;
        int errorCode;

        this.assetObj = asset;
        /*update existing session in native with new media Asset*/
        errorCode = natUpdateSessionWithAsset(asset);
        if (errorCode != 0) {
            throw new MediaException(errorCode);
        }

		return tune(startPlaying);
    }



	/**
	 * Registers a SessionListener for handling stream events.
	 * 
	 * @param listener -
	 *            SessionListener to install
	 */
	public void addSessionListener(SessionListener listener) {
		if (listener != null) {
			sessionListenerObj.addListener(listener);
		}
	}

	/**
	 * Removes a SessionListener for handling stream events.
	 * 
	 * @param listener -
	 *            SessionListener to remove.
	 */
	public void removeSessionListener(SessionListener listener) {
		if (listener != null) {
			sessionListenerObj.removeListener(listener);
		}
	}

	// ////////////////////////////////////////////////////////////////////////////////
	// /////////////////////// private methods
	// //////////////////////////////////////
	// ////////////////////////////////////////////////////////////////////////////////
	/**
	 * Creates the session event and notifies to the Listener.
	 * 
	 * @param msg
	 *            Session Event.
	 * @param groupErrorCode
	 * @param listenerObj
	 */
	private void notifyEvent(int msg, int groupErrorCode,
			SessionListener listenerObj) {
		SessionEvent sessionEvent;

		switch (msg) {
		case MSG_SESSION_CREATE_SUCCESS:
			sessionEvent = new SessionEvent(this);
			listenerObj.sessionCreated(sessionEvent);
			sessionActive = true;
			break;

		case MSG_SESSION_CREATE_FAILURE:
			sessionEvent = new SessionEvent(this, groupErrorCode);
			listenerObj.sessionError(sessionEvent);
			break;

		case MSG_SESSION_DESTROY_SUCCESS:
			sessionEvent = new SessionEvent(this);
			listenerObj.sessionEnded(sessionEvent);
			assetObj = null;
			sessionActive = false;
			break;

		case MSG_SESSION_DESTROY_FAILURE:
			sessionEvent = new SessionEvent(this, groupErrorCode);
			listenerObj.sessionError(sessionEvent);
			break;

		default:
			break;

		}
	}

	protected void finalize()
	{
		natmediaSessionFinalizer();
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
}
