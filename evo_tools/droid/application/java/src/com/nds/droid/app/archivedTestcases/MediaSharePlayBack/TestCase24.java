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
 *  File Name               :   TestCase24.java
 *  Author                  :   Neeta N
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.MediaSharePlayBack;

import com.nds.core.dlna.DLNAAsset;

import com.nds.core.media.Asset;
import com.nds.core.media.HTTPSessionParameters;
import com.nds.core.media.MediaException;
import com.nds.core.media.Session;
import com.nds.core.media.SessionEvent;
import com.nds.core.media.SessionListener;
import com.nds.core.media.SessionParameters;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/** Call a create session twice **/
public class TestCase24 extends TestCase implements SessionListener {

	private Session sessionObj = new Session();
	private SessionParameters sessionParameterObj = new HTTPSessionParameters();
	private DLNAAsset dlnaAssetObj = new DLNAAsset();

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside TestCase24: init()");

		TestLog.debug("Registering a session listener");
		sessionObj.addSessionListener(this);

		stall(10000);

		return true;
	}

	public void execute() {

		TestLog.debug("Inside TestCase24: execute()");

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
			setResult(FAIL);
		}
		stall(10000);

	}

	public void sessionCreated(SessionEvent event) {
		TestLog.debug("Inside sessionCreated:" + " " + "and " + " "
				+ "Error ID for session is: " + event.getErrorCode());

		if (event.getErrorCode() == SessionEvent.SESSION_ERROR_NONE) {
			TestLog.debug("Session is created without any errors");
			try {
				sessionObj.startSession(dlnaAssetObj, sessionParameterObj);
			} catch (MediaException e) {
				TestLog.debug("Media Exception Id is: " + e.getCode());
				if (e.getCode() == MediaException.MEDIA_ERROR_FEATURE_NOT_SUPPORTED) {
					TestLog.debug("Feature is not supported");

					try {

						TestLog.debug("Stop a session");
						sessionObj.stopSession();

					} catch (MediaException e1) {
						TestLog.debug("Media Exception e1-->" + e1.getCode());
						setResult(FAIL);
					}

				} else {
					TestLog.debug("Feature is supported");
					setResult(FAIL);
				}

			}

		}

	}

	public void sessionEnded(SessionEvent event) {

		TestLog.debug("Inside sessionEnded:" + " " + "and " + " "
				+ "Error ID for session is: " + event.getErrorCode());

		if (event.getErrorCode() != SessionEvent.SESSION_ERROR_DESTROY_FAILED) {
			TestLog.debug("Session is destroyed successfully");
			setResult(PASS);
		} else {
			TestLog.debug("Session is not destroyed successfully");
			setResult(FAIL);
		}
	}

	public void sessionError(SessionEvent event) {

		TestLog.debug("Inside sessionError:" + " " + "and " + " "
				+ "Error ID for session is: " + event.getErrorCode());
		setResult(FAIL);

	}

	public void unInit() {

		TestLog.debug("Inside TestCase24: unInit()");
		sessionObj.removeSessionListener(this);
		dlnaAssetObj = null;
		sessionObj = null;
		sessionParameterObj = null;

	}
}
