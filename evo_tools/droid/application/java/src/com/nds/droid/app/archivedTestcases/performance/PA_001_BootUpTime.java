/*************************************************************************************************************
 *  Copyright (c) 2009  :  Cisco Video Technologies 
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 **************************************************************************************************************
 *
 *  Project Name            :  Engine DROID
 *  Task/Module Name   	    :  Performance Automation
 *  File Name               :  PA_001_BootUpTime.java
 *  Author                  :  Ajayk
 *
 **************************************************************************************************************/

package com.nds.droid.app.testcases.performance;

import com.nds.core.epg.performance.PerformanceAnalysisImpl;
import com.nds.droid.app.helper.CFGDataHelper;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.performance.PerformanceAnalysis;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;

public class PA_001_BootUpTime extends TestCase {

	private String testcaseName = "PA_001_BootUpTime";
	private int bootUptime = 0;
	private int channelTuned = 0;
	private SIManager siManager = null;
	private boolean status = false;
	private PerformanceAnalysis perfAnalysis = null;
	private int bootUpTimeNeeded = 0;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug(" " + testcaseName + " init start");
		CFGDataHelper cfgHelper = new CFGDataHelper();
		channelTuned = cfgHelper.getActTS_Default_Service();
		bootUpTimeNeeded = cfgHelper.getBootUpTime();
		ServiceSelector serviceSelector = new ServiceSelector();
		try {
			siManager = SIManager.getInstance();
			DVBServiceLocator locator = (DVBServiceLocator) siManager
					.getServiceLocator(channelTuned);
			perfAnalysis = PerformanceAnalysis.getInstance();
			perfAnalysis.setChannelChangeRequest(locator);
			serviceSelector.tuneToChannel(channelTuned);
			status = true;

		} catch (IllegalArgumentException e) {
			TestLog.debug("" + testcaseName + " IllegalArgumentException ");
			e.printStackTrace();
		} catch (ServiceNotFoundException e) {
			TestLog.debug("" + testcaseName + " ServiceNotFoundException ");
			e.printStackTrace();
		} catch (InvalidLocatorException e) {
			TestLog.debug("" + testcaseName + " InvalidLocatorException ");
			e.printStackTrace();
		} catch (StreamException e) {
			TestLog.debug("" + testcaseName + " StreamException ");
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.debug("" + testcaseName + " InvalidParameterException ");
			e.printStackTrace();
		}
		bootUpTimeNeeded = (int) (bootUpTimeNeeded * 2);
		stall(bootUpTimeNeeded );
		return status;
	}

	public void execute() {

		TestLog.debug("" + testcaseName + " execute start");
		bootUptime = perfAnalysis.getBootUpTime();
		TestLog.debug("" + testcaseName + " execute ends");
	}

	public void unInit() {

		TestLog.debug("" + testcaseName + " uninit start bootUptime = "
				+ bootUptime + " and bootUpTimeNeeded = " + bootUpTimeNeeded);
		TestLog.debug("bootUptime = " + bootUptime);
		if (bootUptime < bootUpTimeNeeded)
			setResult(PASS);
		else
			setResult(FAIL);
		if (siManager != null) {
			siManager = null;
		}
		TestLog.debug("" + testcaseName + " uninit end");
	}

}
