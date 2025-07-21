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
 *  File Name               :   TestCase4.java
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

/** Create a session by passing valid and invalid parameter in setURLString **/

public class TestCase4 extends TestCase implements SessionListener {

	private Session sessionObj = new Session();
	private SessionParameters sessionParameterObj = new HTTPSessionParameters();
	private DLNAAsset dlnaAssetObj = new DLNAAsset();
	private boolean isCaught;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside TestCase4: init()");

		TestLog.debug("Registering Session Listener");

		sessionObj.addSessionListener(this);

		stall(10000);

		return true;
	}

	public void execute() {

		TestLog.debug("Inside TestCase4: execute()");

		try {
			dlnaAssetObj
					.setURLString(
							MediaSharePlayBackSuite.http_url,
							Asset.URL_TYPE_RTSP);

			TestLog.debug("set asset url string is :"
					+ dlnaAssetObj.getURLString() + "set Asset url type is :"
					+ dlnaAssetObj.getURLType());
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException ::" + e.getMessage());
			isCaught = true;
		}

		if (isCaught) {
			try {
				sessionObj.startSession(dlnaAssetObj, sessionParameterObj);
			} catch (MediaException e) {
				TestLog.debug("Media Exception Id is: " + e.getCode());
			}
		}

	}

	public void sessionCreated(SessionEvent event) {

		TestLog.debug("Inside sessionCreated:" + " " + "and " + " "
				+ "Error ID for session is: " + event.getErrorCode());

		setResult(FAIL);

	}

	public void sessionEnded(SessionEvent event) {

		TestLog.debug("Inside sessionEnded:" + " " + "and " + " "
				+ "Error ID for session is: " + event.getErrorCode());
		setResult(FAIL);

	}

	public void sessionError(SessionEvent event) {

		TestLog.debug("Inside sessionError:" + " " + "and " + " "
				+ "Error ID for session is: " + event.getErrorCode());
		if (event.getErrorCode() == SessionEvent.SESSION_ERROR_CREATE_FAILED) {

			TestLog.debug("Session Creation failed");
			setResult(PASS);
		} else {
			TestLog.debug("Session is created");
			setResult(FAIL);
		}

	}

	public void unInit() {

		TestLog.debug("Inside TestCase4: unInit()");
		sessionObj.removeSessionListener(this);
		dlnaAssetObj = null;
		sessionObj = null;
		sessionParameterObj = null;

	}

}
