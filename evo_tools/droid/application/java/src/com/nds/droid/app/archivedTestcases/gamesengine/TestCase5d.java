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
 *  File Name               :  TestCase5d.java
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
 * Validate the error message of the Games Engine Exception
 * 
 */
public class TestCase5d extends TestCase {

	private GamesEngineException gameengexception;

	private final String message = "GameEngine exception constructor ";

	public boolean init(String sequenceId, TestCaseParam param) {

		return true;
	}

	public void execute() {

		try {
			gameengexception = new GamesEngineException(message);
			String currentMessage = gameengexception.getMessage();
			if (currentMessage.equals(message)) {
				setResult(PASS);
			} else {
				TestLog
						.debug("[TestCase5d] [execute] Mismatch in the error message: Fail the test case actual message"
								+ currentMessage + "Expected message" + message);
				setResult(FAIL);
			}
		} catch (Exception e) {
			TestLog.debug("[TestCase5d] [execute] Exception caught "
					+ "while creating Game engine exception");
			setResult(FAIL);
		}

	}

	public void unInit() {
		System.gc();
	}
}
