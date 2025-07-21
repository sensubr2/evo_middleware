/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name  :  Parental Lock
 *  File Name           	:  TestCase4.java
 *  Author              	:  tusharp
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.ParentalLock;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.videoguard.VideoGuardManager;

/**
 * Enter a wrong PIN.
 **/

public class TestCase4 extends TestCase {

	private boolean passwordVerify = false;

	public boolean init(String SequenceId, TestCaseParam tcp) {

		TestLog.debug("Entering TestCase4: init ");
		return true;

	}

	public void execute() {

		TestLog.debug("Entering TestCase4: xecute ");

		/* get the wrong password from the ParentalLockSuite */
		TestLog.debug("[execute()] defaultPassword= "+ParentalLockSuite.newPassword);
		
		passwordVerify = VideoGuardManager.getInstance()
				.verifyPassword(ParentalLockSuite.newPassword);
		
		TestLog.debug("[execute()] passwordVerify of new pin = " + passwordVerify);

		TestLog.debug("[execute()] passwordVerify = " + passwordVerify);
	}

	public void unInit() {

		TestLog.debug("Entering TestCase4: unInit");
		
		if (!passwordVerify) {
			TestLog.debug("[unInit()] Password verify failed for wrong pin. Testcase PASS");
			setResult(PASS);
		} else {
			TestLog.debug("[unInit()] Password verify passed for wrong pin. Testcase FAIL");
			setResult(FAIL);
		}

	}
}
