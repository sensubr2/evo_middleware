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
 *  File Name           :  TestCase3.java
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

/** This testcase sets the hybrid mode (SAT+ IP) and verifies it via get API **/

public class TestCase3 extends TestCase {
	private SystemManager systemManager = null;
	private static final int MAX_FRONT_END = 2;
	boolean status = true;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside init");
		systemManager = SystemManager.getInstance();
		return status;
	}

	public void execute() {
		TestLog.debug("Inside execute");
		int[] frontEndType = new int[MAX_FRONT_END];
		int[] nvramFrontEndType = null;
		int count = 0;
		int testCaseStatus = FAIL;

		try {
			frontEndType[count] = FrontEndType.SATELLITE;
			frontEndType[count++] = FrontEndType.IP;
			systemManager.selectFrontEndTypes(frontEndType);
			nvramFrontEndType = systemManager.getSelectedFrontEndTypes();			
				for (count = 0; count < nvramFrontEndType.length; count++) 
					{
						if ((nvramFrontEndType[count]== FrontEndType.SATELLITE) ||(nvramFrontEndType[count]==FrontEndType.IP))							 
						{
						testCaseStatus = PASS;						
						} 
						else {
						TestLog
								.debug("Front end type set by the user and in the NVRAM are not same");
						testCaseStatus = FAIL;
						break;
					}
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

