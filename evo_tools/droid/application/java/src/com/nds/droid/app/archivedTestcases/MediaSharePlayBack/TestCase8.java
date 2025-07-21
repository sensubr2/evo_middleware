/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.

 *
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   com.nds.droid.app.testcases.MediaSharePlayBack
 *  File Name               :   TestCase8.java
 *  Author                  :   Neeta N
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.MediaSharePlayBack;

import com.nds.core.dlna.DLNAAsset;

import com.nds.core.media.Asset;
import com.nds.core.media.HTTPSessionParameters;
import com.nds.core.media.MediaException;
import com.nds.core.media.PlayerBufferStatus;
import com.nds.core.media.Session;
import com.nds.core.media.SessionEvent;
import com.nds.core.media.SessionListener;
import com.nds.core.media.SessionParameters;
import com.nds.core.media.Stream;
import com.nds.core.media.StreamEvent;
import com.nds.core.media.StreamListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Create a session, play,pause,and resume the play on stream, stop the stream
 * and then stop a session
 **/

public class TestCase8 extends TestCase implements SessionListener,
		StreamListener {

	private Session sessionObj = new Session();
	SessionParameters sessionParameterObj = new HTTPSessionParameters();
	DLNAAsset dlnaAssetObj = new DLNAAsset();
	private boolean sessionCreated;
	private Stream streamObj;
	private boolean startPlaying;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside TestCase8:init()");

		TestLog.debug("Registering session listener");
		sessionObj.addSessionListener(this);

		dlnaAssetObj
				.setURLString(
						MediaSharePlayBackSuite.http_url,
						Asset.URL_TYPE_HTTP);

		TestLog.debug("set asset url string is :" + dlnaAssetObj.getURLString()
				+ "set Asset url type is :" + dlnaAssetObj.getURLType());

		try {
			sessionObj.startSession(dlnaAssetObj, sessionParameterObj);
		} catch (MediaException e) {
			TestLog.debug("Media Exception Id is: " + e.getCode());
		}

		stall(10000);

		return true;
	}

	public void execute() {

		TestLog.debug("Inside TestCase8:execute()");

		if (sessionCreated) {

			try {
				TestLog.debug("Tunning aftr session creation");

				streamObj = sessionObj.tune(startPlaying);

				TestLog.debug("Registering a StreamListener");

				streamObj.addStreamListener(this);

				stall(10000);

				TestLog.debug("Trigger play on the stream");

				streamObj.play(
						MediaSharePlayBackSuite.DEFAULT_INITIAL_NUMERATOR,
						MediaSharePlayBackSuite.DEFAULT_INITIAL_DENOMINATOR);

			} catch (MediaException e) {
				TestLog.debug("Media Exception Id is: " + e.getCode());
				setResult(FAIL);
			}
		}

	}

	public void sessionCreated(SessionEvent event) {
		TestLog.debug("Inside sessionCreated:" + " " + "and " + " "
				+ "Error ID for session is: " + event.getErrorCode());

		if (event.getErrorCode() == SessionEvent.SESSION_ERROR_NONE) {
			TestLog.debug("Session is created without any errors");
			sessionCreated = true;

		}
	}

	public void sessionEnded(SessionEvent event) {

		TestLog.debug("Inside sessionEnded:" + " " + "and " + " "
				+ "Error ID for session is: " + event.getErrorCode());

		if (event.getErrorCode() != SessionEvent.SESSION_ERROR_DESTROY_FAILED) {
			TestLog.debug("Session has ended successfully");
			setResult(PASS);
		} else {

			TestLog.debug("Session not ended");
			setResult(FAIL);
		}

	}

	public void sessionError(SessionEvent event) {

		TestLog.debug("Inside sessionError:" + " " + "and " + " "
				+ "Error ID for session is: " + event.getErrorCode());
		setResult(FAIL);

	}

	public void bufferStatusChanged(PlayerBufferStatus status) {
		TestLog.debug("Inside bufferStatusChanged " + " and " + " "
				+ "Stream status is: " + status.getBufferStatus());
		setResult(FAIL);

	}

	public void modeChanged(StreamEvent event) {

		try {
			TestLog.debug("Inside modeChange:" + " and " + " "
					+ "Changed mode is: " + streamObj.getMode());

			if (streamObj.getMode() == Stream.STREAM_MODE_PLAYING) {
				TestLog.debug("Stream mode is playing");
				TestLog.debug("Pausing a stream");
				streamObj.pause();

			}

			if (streamObj.getMode() == Stream.STREAM_MODE_PAUSED) {

				TestLog.debug("Inside Stream Paused-->" + streamObj.getMode());

				TestLog.debug("Stream is paused");

				TestLog.debug("Calling a resume() method on stream");
				streamObj.resume(Stream.STREAM_POSITION_CURRENT,
						MediaSharePlayBackSuite.DEFAULT_INITIAL_DENOMINATOR);

			}

			if (streamObj.getMode() == Stream.STREAM_MODE_STOPPED) {

				TestLog.debug("Stream is stopped playing");

				TestLog.debug("Call stop session");
				sessionObj.stopSession();

			}

		} catch (MediaException e) {
			TestLog.debug("Media Exception:--> " + e.getMessage());
			setResult(FAIL);
		}

	}

	public void positionChanged(StreamEvent event) {

		TestLog.debug("Inside speedChanged:" + " and " + " "
				+ "Position id is: " + event.getPosition());
		setResult(FAIL);

	}

	public void speedChanged(StreamEvent event) {
		TestLog.debug("Inside speedChanged:" + " and " + " " + "speed is: "
				+ event.getSpeed());
		try {

			if (event.getMode() != StreamEvent.STREAM_ERROR_POSITION_CHANGE_FAILED) {

				TestLog.debug(" Stream speed has changed");
				TestLog.debug("Calling stop stream");
				streamObj.stop();

			}
		} catch (MediaException e) {
			TestLog.debug("Media Exception:--> " + e.getCode());
			setResult(FAIL);

		}

	}

	public void streamError(StreamEvent event) {
		TestLog.debug("Inside StreamError:" + " and " + " " + "Error id is: "
				+ event.getErrorCode());
		setResult(FAIL);

	}

	public void unInit() {

		TestLog.debug("Inside TestCase8: unInit()");
		sessionObj.removeSessionListener(this);
		streamObj.removeStreamListener(this);
		dlnaAssetObj = null;
		sessionObj = null;
		sessionParameterObj = null;

	}

}
