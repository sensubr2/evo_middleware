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
 *  Task/Module Name        :   com.nds.droid.app.testcases.OTT_DRM
 *  File Name               :   OTTDRM_008_HybridNetworkConnectivity.java
 *  Author                  :   Asim Arunava Sahoo
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmServices;

import com.nds.droid.framework.util.TestLog;
import com.nds.core.ip.IPDiagnostics;
import com.nds.core.ip.IPException;
import com.nds.core.ip.IPManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * <Strong><h1>prerequisites :: STB must be boot up with network connectivity</h1>
 * </strong> <Strong><h1>Check for Network Connectivity</h1></Strong>
 * 
 * <strong>Steps:</strong>
 * <p>
 * <ol>
 * <li>create ipDiagnostics instance using API
 * IPManager.getInstance().getIPDiagnostics() <br>
 * <li>Check IP status using API ipDiagnostics.IP_STATUS_SUCCESS</li>
 *</ol>
 *</p>
 * 
 */

public class OTTDRM_028_HybridNetworkConnectivity extends TestCase {

	private IPDiagnostics ipDiagnostics = null;
	private int connectionStatus;
	private String className = "OTTDRM_028_HybridNetworkConnectivity: ";
	private boolean resultStatus;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(className + " Init() Start");
		showMessage("Waiting 30 sec using Thread");
		try {
			TestLog.info("JVM version "+System.getProperty("java.version"));
			Thread t = Thread.currentThread();
			TestLog.info("Thread Name"+t.getName() + " Priority "+ t.getPriority() + " class belongs" +t.getClass());
			Thread.sleep(30 * 1000);
		} catch (Exception e) {
			TestLog.info("Exception in Thread "+e.getClass() +" Message is "+e.getMessage());
			e.printStackTrace();

		}
		return true;
	}

	public void execute() {
		TestLog.info(className + "Inside execute");
		TestLog.info("Implementing Thread and sleep");
		TestLog.info("Curr time run b1 ->" + System.currentTimeMillis());
		
		TestLog.info("Curr time run b2 ->" + System.currentTimeMillis());
		try {
			ipDiagnostics = IPManager.getInstance().getIPDiagnostics();
			connectionStatus = ipDiagnostics.getIPConnectionStatus();
			TestLog.info(className + " execute() ConnectionStatus:: " + connectionStatus);
			if (connectionStatus == ipDiagnostics.IP_STATUS_SUCCESS) {
				resultStatus = true;
				TestLog.info(className + " execute() ConnectionStatus IPAcquired");
			}

		} catch (IPException e) {
			TestLog.info("IPException in execute()");
		} catch (Exception e) {
			TestLog.info("Exception in execute()");
		}
		TestLog.info("Curr time run b3 ->" + System.currentTimeMillis());
	}

	public void unInit() {

		TestLog.info(className + "Inside unInit()");

		if (resultStatus) {
			TestLog.info(className + "PASS");
			setResult(PASS);
		} else {
			TestLog.info(className + "FAIL");
			setResult(FAIL);
		}
		
		ipDiagnostics = null;

	}

}
