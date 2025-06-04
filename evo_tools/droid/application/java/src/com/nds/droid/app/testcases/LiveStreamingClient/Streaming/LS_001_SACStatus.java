/*****************************************************************************
 *  Copyright (c) 2009  : CISCO Video Technologies Pvt. Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  Engine DROID
 *  Task/Module Name   		:  LiveStreaming
 *  File Name               :  LS_001_SACStatus.java
 *  Author                  :  Asif Kamal
 *	Date					:  01/16/2014
 *****************************************************************************/

package com.nds.droid.app.testcases.LiveStreamingClient.Streaming;

import com.nds.droid.app.testcases.LiveStreamingClient.LiveStreamingClientHelper.LiveStreamingClientHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.diagnostics.DiagnosticsException;
import com.nds.epg.videoguard.SACStatus;

/*
 *After box boot_up check the SAC(SAC1.0 and SAC2.0) status whether it is established or not.
 * 
 *Steps
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 *get SAC status from LiveStreamingHelper
 *pass the testcase if SAC status is SACStatus.SAC_STATUS_SUCCESS
 *::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::: 
 */

public class LS_001_SACStatus extends TestCase {
	private String testCaseName = "LS_001_SACStatus";
	private LiveStreamingClientHelper liveStreamingHelper = null;
	private SACStatus sacStatus = null;
	private boolean result;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(testCaseName + "  init() : start ");
		boolean status = false;
		try {
			liveStreamingHelper = new LiveStreamingClientHelper();
			sacStatus = liveStreamingHelper.getSacStatus();
			status = true;
		} catch (DiagnosticsException e) {
			TestLog.info("DiagnosticsException in init");
		}
		TestLog.info(testCaseName + "  init() : end ");
		return status;
	}
	
	public void execute() {
		TestLog.info(testCaseName + "  execute() : start ");
		if(sacStatus != null) {
			if(sacStatus.getStatus() == SACStatus.SAC_STATUS_SUCCESS) {
				TestLog.info("SAC status is :: "+sacStatus.getStatus());
				result = true;
			} else {
				/*FAIL THE TEST CASE */
				TestLog.info("SAC status is other than SAC_STATUS_SUCCESS "+sacStatus.getStatus());
			}
		} else {
			/*FAIL THE TEST CASE */
			TestLog.info("SAC status is null");
		}
		TestLog.info(testCaseName + "  execute() : end ");
	}

	public void unInit() {
		TestLog.info(testCaseName + "  unInit() : start ");
		if (result) 
			setResult(PASS);
		else 
			setResult(FAIL);
		liveStreamingHelper = null;
		sacStatus = null;
		TestLog.info(testCaseName + "  unInit() : end ");
	}
}
