/* ***************************************************************************
 *  Created on Feb 9, 2009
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
 *  Task/Module Name    :  SampleSuite 
 *  File Name           :  SampleSuiteSuite.java
 *  Author              :  basavantak
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.SampleSuite;

import java.util.Timer;
import java.util.TimerTask;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * @author basavantak
 * 
 *         TODO To change the template for this generated type comment go to
 *         Window - Preferences - Java - Code Style - Code Templates
 */
public class SampleSuiteSuite extends Suite {

    public void init(TestCaseParam param) {
	StartTimer(50);
	stall(200);
	setResult(PASS);
    }

    public void unInit() {
	stopTimer();
    }

    Timer timer = null;
    LocalTimerTask LTTask = null;
    boolean bIsFirstTime = false;

    public class LocalTimerTask extends TimerTask {
	public void run() {
	    waitAgain(2000);
	}
    }

    private int StartTimer(long TimeOutForCallBack) {
	TestLog
		.debug("Asking for timer BeyondMaxEventsBookedTestAggregate Time Out:"
			+ TimeOutForCallBack);
	try {
	    if (timer != null) {
		timer.cancel();
		timer = null;
	    }
	    timer = new Timer();
	    if (LTTask != null) {
		LTTask.cancel();
		LTTask = null;
	    }
	    LTTask = new LocalTimerTask();
	    timer.schedule(LTTask, TimeOutForCallBack);
	} catch (IllegalStateException e) {
	    e.printStackTrace();
	    TestLog.fwLog("Exception Caught:" + e.getMessage());
	}
	return 0;
    }

    private void stopTimer() {

	if (timer != null) {
	    timer.cancel();
	    timer = null;
	}
	if (LTTask != null) {
	    LTTask.cancel();
	    LTTask = null;
	}
    }

    private void waitAgain(int waitPeriod) {
    	stall(waitPeriod);
    }
}
