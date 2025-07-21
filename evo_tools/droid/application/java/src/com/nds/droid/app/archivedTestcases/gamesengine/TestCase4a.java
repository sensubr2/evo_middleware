/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  NDS Core EPG Engine
 *  Task/Module Name        :  Games Engine
 *  File Name               :  TestCase4a.java
 *  Author                  :  Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.gamesengine;

import com.nds.core.gamesengine.GamesEngineException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * Create a games Exception object using with default constructor and validate
 * the error message not null and message is same as the message used in the
 * constructor
 * 
 */
public class TestCase4a extends TestCase {

	private GamesEngineException gee;
	private String message = "Message to be tested";

	public boolean init(String sequenceId, TestCaseParam param) {
		return true;
	}

	public void execute() {
		try {
			gee = new GamesEngineException(message);
		} catch (Exception e) {
			TestLog.debug("[TestCase4a] [execute] " + e.getMessage());
		}

		String currentErrorMessage = "";
		if ((currentErrorMessage = gee.getErrorMessage()) != null
				&& message.equals(gee.getMessage())) {
			TestLog.debug("[TestCase4a] [execute] retrieved error message"
					+ currentErrorMessage);
			setResult(PASS);
		} else {
			TestLog
					.debug("[TestCase4a] [execute] Message created and message retrieved does not match"
							+ gee.getErrorMessage());
			setResult(FAIL);
		}
	}

	public void unInit() {
		System.gc();
	}

}
