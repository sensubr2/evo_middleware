/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC Droid
 *  Task/Module Name        :   com.nds.droid.app.testcases.eHDD
 *  File Name               :   EHDD_010_checkEntitlementForUsageOfEHDD.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.eHDD;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.videoguard.VideoGuardManager;

/**
 * </strong> <Strong><h1>check Entitlement bit of smart card for usage of Expansion Disk  </h1></Strong>
 * 
 * <strong>Steps:</strong>
 * <p>
 * <ol>
 * 
 * <li>create videoGuardManager instance <br>
 * systemManager = SystemManager.getInstance()</li>
 * <li>get personal bytes from smart card for authorization to use eHDD using API videoGuardManager.isXtvSupported() </li>
 * </ol>
 * </p>
 */


/*
 * Test Case Description:
 * [Steps]-
 * 1)check Entitlement bit of smart card 
 * for usage of Expansion Disk   
 */
public class EHDD_010_checkEntitlementForUsageOfEHDD extends TestCase {

	private VideoGuardManager videoGuardManager = null;
	private boolean resultStatus;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("EHDD_010_checkEntitlementForUsageOfEHDD init() start");

		// get VideoGuardManager instance using getInstance() API
		videoGuardManager = VideoGuardManager.getInstance();

		return true;
	}

	public void execute() {
		TestLog.info("EHDD_010_checkEntitlementForUsageOfEHDD execute() start");

			/*
			 * To get personal bytes from smart card for authorization to use
			 * eHDD
			 */
			resultStatus = videoGuardManager.isXtvSupported();

	
	}

	public void unInit() {
		TestLog.info("EHDD_010_checkEntitlementForUsageOfEHDD unInit() start");

		videoGuardManager = null;

		if (resultStatus) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

}
