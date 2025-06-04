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
 *  File Name               :   TestCase1.java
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

/** Create a session with  HTTP as parameter in setURLString **/
public class TestCase1 extends TestCase implements SessionListener {

	private Session sessionObj = new Session();
	private SessionParameters sessionParameterObj = new HTTPSessionParameters();
	private DLNAAsset dlnaAssetObj = new DLNAAsset();
	private boolean sessionCreated;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside TestCase1: init()");

		TestLog.debug("Registering a session listener");

		sessionObj.addSessionListener(this);

		dlnaAssetObj.setURLString("http://", Asset.URL_TYPE_HTTP);

		TestLog.debug("set asset url string is :" + dlnaAssetObj.getURLString()
				+ "set Asset url type is :" + dlnaAssetObj.getURLType());

		try {
			sessionObj.startSession(dlnaAssetObj, sessionParameterObj);
		} catch (MediaException e) {
			TestLog.debug("Media Exception Id is: " + e.getCode());
			setResult(FAIL);
		}

		stall(10000);

		return true;
	}

	public void execute() {

		TestLog.debug("Inside TestCase1: execute()");

		TestLog.debug("Session -->" + sessionCreated);

		if (sessionCreated) {

			try {
				sessionObj.stopSession();
				stall(10000);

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
			stall(0);
		}

	}

	public void sessionEnded(SessionEvent event) {

		TestLog.debug("Inside sessionEnded:" + " " + "and " + " "
				+ "Error ID for session is: " + event.getErrorCode());

		if (event.getErrorCode() != SessionEvent.SESSION_ERROR_DESTROY_FAILED) {
			TestLog.debug("Session has ended successfully");
			setResult(PASS);
		} else {
			TestLog.debug("Session has ended unsuccessfully");
			setResult(FAIL);
		}

		stall(0);

	}

	public void sessionError(SessionEvent event) {
		TestLog.debug("Inside sessionError:" + " " + "and " + " "
				+ "Error ID for session is: " + event.getErrorCode());
		setResult(FAIL);

	}

	public void unInit() {

		TestLog.debug("Inside TestCase1: unInit()");
		sessionObj.removeSessionListener(this);
		dlnaAssetObj = null;
		sessionObj = null;
		sessionParameterObj = null;
		sessionCreated = false;

	}

}
