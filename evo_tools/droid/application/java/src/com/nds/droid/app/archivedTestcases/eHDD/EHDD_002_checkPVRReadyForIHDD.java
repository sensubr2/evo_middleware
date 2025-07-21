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
 *  File Name               :   EHDD_002_checkPVRReadyForIHDD.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */


package com.nds.droid.app.testcases.eHDD;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.PVRException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.epg.system.SystemStateChangeListener;



/**
 * </strong> <Strong><h1>Test Suite to check STB is in PVR mode or not</h1></Strong>
 * 
 * <strong>Steps:</strong>
 * <p>
 * <ol>
 * <li>create systemManager instance <br>
 * systemManager = SystemManager.getInstance()</li>
 * <li> register for system state change from DVR Lite to PVR using registerSystemStateChangeListener() API <br>
 * deviceManager.registerSystemStateChangeListener(this) wait for notification</li>
 * get current status of system using getSystemState() API before enable PVR mode
 * <li>if System Sate is not in PVR Mode then Enable PVR Mode   
 * Enable PVRMODE using API systemManager.enablePVRMode()</li>
  *</ol>
 *</p>
 */

/*
 * Test Case Description:
 * [Steps]-
 * 1)check STB is in PVR mode or not
 * 2)if it is not in PVR mode then make PVR mode
 */
public class EHDD_002_checkPVRReadyForIHDD extends TestCase implements
		SystemStateChangeListener {

	private SystemManager systemManager = null;
	private boolean resultStatus;
	private String className = "EHDD_002_checkPVRReadyForIHDD";

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(className+" init() start");

		// get SystemManager instance using getInstance() API
		systemManager = SystemManager.getInstance();

		try {
			/*
			 * register for system state change from DVR Lite to PVR using
			 * registerSystemStateChangeListener() API
			 */
			systemManager.registerSystemStateChangeListener(this);
		} catch (IllegalArgumentException e) {
			TestLog
					.info("IllegalArgumentException in registerSystemStateChangeListener() : "
							+ e.getMessage());
			resultStatus = false;
		}

		return true;
	}

	public void execute() {
		TestLog.info(className+" execute() start");

		int pvrStatus;

		/*
		 * get current status of system using getSystemState() API before enable
		 * PVR mode
		 */

		pvrStatus = systemManager.getSystemState();
		TestLog.info(className+" execute() pvrStatus : "
				+ pvrStatus);

		if (pvrStatus != SystemState.PVR_MODE) {

			try {
				// enable PVR mode using enablePVRMode()API
				systemManager.enablePVRMode();
				stall(eHDDSuite.STALL_TIME_MIN);
			} catch (PVRException e) {
				TestLog.info("PVRException in enablePVRMode()--> execute() : "
						+ e.getMessage());
			}

		} else {
			TestLog
					.info(className+" execute() : it is already in PVR MOde");
			resultStatus = true;
		}
	}

	// get System State Changed notification
	public void notifySystemStateChanged(int state) {
		TestLog
				.info(className+" notifySystemStateChanged() : state : "
						+ state);

		if (state == SystemState.PVR_MODE) {
			TestLog
					.info(className+" notifySystemStateChanged() : System is in PVR_MODE.");
			resultStatus = true;
			TestLog.info(className +"PASSED");
			stall(eHDDSuite.STALL_ZERO);
		} else {
			TestLog
					.info(className+" notifySystemStateChanged() : System is not in PVR_MODE.");
			resultStatus = false;
		}
	}

	public void unInit() {
		TestLog.info(className+" unInit() start");
		systemManager.deregisterSystemStateChangeListener(this);
		systemManager = null;

		if (resultStatus) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

}
