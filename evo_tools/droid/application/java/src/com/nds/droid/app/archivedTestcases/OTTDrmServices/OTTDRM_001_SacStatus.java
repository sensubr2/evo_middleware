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
 *  File Name               :   OTT_DRM_TESTCASE_001_SacStatus.java
 *  Author                  :   Asim Arunava Sahoo
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTTDrmServices;

import java.util.Timer;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.diagnostics.DiagnosticsManager;
import com.nds.epg.videoguard.SACStatus;

/**
 * <Strong><h1>prerequisites :: STB must be boot up with network connectivity</h1>
 * </strong> <Strong><h1>get the SAC Status</h1></Strong>
 * 
 * <strong>Steps:</strong>
 * <p>
 * <ol>
 * <li>create DiagnosticsManager instance <br>
 * using API DiagnosticsManager.getInstance()</li>
 * 
 * <li>get SAC Status using API
 * DiagnosticsManager.getInstance().getDRMDiagnostics().getSACStatus()</li>
 * <li>if SAC Status is SAC_STATUS_SUCCESS then test case passed</li>
 * <br>
 *</ol>
 *</p>
 * 
 */

public class OTTDRM_001_SacStatus extends TestCase {

	private String className = "OTTDRM_001_SacStatus: ";
	private boolean resultStatus;
	private int sacValue = -1;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(className + " Init() Start");
		stall(30 * 1000);
		return true;
	}

	public void execute() {
		TestLog.info(className + "Inside execute()");

		try {
			sacValue = DiagnosticsManager.getInstance().getDRMDiagnostics().getSACStatus().getStatus();
		} catch (DiagnosticsException e) {
			TestLog.info(className + "DiagnosticsException happened Inside execute()");
		}catch (Exception e) {
			TestLog.info(className + "Exception happened Inside execute()"+e.getClass().getName());
		}
		TestLog.info("sacValue in execute()::" + sacValue);
		 
		switch (sacValue) {

		case SACStatus.SAC_STATUS_SUCCESS:
			TestLog.info(className + "in SWITCH SAC_STATUS_SUCCESS");
			resultStatus = true;
			break;
		case SACStatus.SAC_STATUS_COMMUNICATION_ERROR:
			TestLog.info(className + "execute() SAC_STATUS_COMMUNICATION_ERROR");
			resultStatus = false;
			break;
		case SACStatus.SAC_STATUS_DEVICE_LIMIT_EXCEEDED:
			TestLog.info(className + "execute() SAC_STATUS_DEVICE_LIMIT_EXCEEDED");
			resultStatus = false;
			break;
		case SACStatus.SAC_STATUS_DEVICE_PROBLEM_ERROR:
			TestLog.info(className + "execute() SAC_STATUS_DEVICE_PROBLEM_ERROR");
			resultStatus = false;
			break;
		case SACStatus.SAC_STATUS_INVALID_CREDENTIALS_ERROR:
			TestLog.info(className + "execute() SAC_STATUS_INVALID_CREDENTIALS_ERROR");
			resultStatus = false;
			break;
		case SACStatus.SAC_STATUS_NETWORK_ERROR:
			TestLog.info(className + "execute() SAC_STATUS_NETWORK_ERROR");
			resultStatus = false;
			break;
		case SACStatus.SAC_STATUS_SERVER_ERROR:
			TestLog.info(className + "execute() SAC_STATUS_COMMUNICATION_ERROR");
			resultStatus = false;
			break;
		case SACStatus.SAC_STATUS_UNKNOWN_ERROR:
			TestLog.info(className + "execute() SAC_STATUS_UNKNOWN_ERROR");
			resultStatus = false;
			break;
		case SACStatus.SAC_STATUS_USER_CREDENTIALS_ERROR:
			TestLog.info(className + "execute() SAC_STATUS_USER_CREDENTIALS_ERROR");
			resultStatus = false;
			break;
		}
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

	}

}
