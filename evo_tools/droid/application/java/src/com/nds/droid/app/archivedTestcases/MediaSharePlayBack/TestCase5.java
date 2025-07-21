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
 *  File Name               :   TestCase5.java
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

/** Stop a session without creating it **/

public class TestCase5 extends TestCase implements SessionListener {

	private Session sessionObj = new Session();
	SessionParameters sessionParameterObj = new HTTPSessionParameters();
	DLNAAsset dlnaAssetObj = new DLNAAsset();

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside TestCase5: init()");

		TestLog.debug("Registering a session listener");
		sessionObj.addSessionListener(this);

		dlnaAssetObj.setURLString("http://", Asset.URL_TYPE_HTTP);

		TestLog.debug("set asset url string is :" + dlnaAssetObj.getURLString()
				+ "set Asset url type is :" + dlnaAssetObj.getURLType());

		return true;
	}

	public void execute() {

		TestLog.debug("Inside TestCase5: execute()");

		try {

			TestLog.debug("Call stop session without creating it");
			sessionObj.stopSession();

		} catch (MediaException e) {
			TestLog.debug("Media Exception Id is: " + e.getCode());
			if (e.getCode() == MediaException.MEDIA_ERROR_UNKNOWN) {
				TestLog.debug("Error has occured");
				setResult(PASS);
			} else {
				TestLog.debug("There is no Error");
				setResult(FAIL);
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
		setResult(FAIL);

	}

	public void unInit() {

		TestLog.debug("Inside TestCase5: unInit()");
		sessionObj.removeSessionListener(this);
		dlnaAssetObj = null;
		sessionObj = null;
		sessionParameterObj = null;

	}

}
