/* ***************************************************************************
 *  Created on Feb 15, 2011
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  OTT
 *  File Name           :  TestCase5.java
 *  Author              :  Anoop Samar
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTT;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.FrontEndType;

/* Test case to validate the IP front end type in NVRAM thru old API. */

public class TestCase5 extends TestCase {
	private SystemManager systemManager = null;
	public final static byte MAX_FRONT_END = 1;
	boolean status = true;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside init");
		systemManager = SystemManager.getInstance();
		return status;
	}

	public void execute() {
		TestLog.debug("Inside execute");
		int frontEndType = FrontEndType.IP;
		int nvramFrontEndType = 0;
		int testCaseStatus = FAIL;

		try {
			systemManager.selectFrontEndType(frontEndType);
			nvramFrontEndType = systemManager.getSelectedFrontEndType();
			if (frontEndType == nvramFrontEndType) {
				testCaseStatus = PASS;
			} else {
				TestLog
						.debug("Front end type set by the user and in the NVRAM are not same");
				testCaseStatus = FAIL;
			}
		} catch (PersistentStoreException e) {
			TestLog.debug("PersistentStoreException");
			e.printStackTrace();
			testCaseStatus = FAIL;
		}
		setResult(testCaseStatus);
	}

	public void unInit() {
		TestLog.debug("Inside uninit");
		systemManager = null;
	}

}

