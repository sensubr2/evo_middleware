/* ***************************************************************************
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
 *  Task/Module Name    :  com.nds.droid.framework.testapp.AsyncController
 *  File Name           :  AsyncController.java
 *  Author              :  prashanthnp
 *
 ******************************************************************************/
package com.nds.droid.framework.testapp;

import java.util.Timer;
import java.util.TimerTask;

import com.nds.droid.framework.util.ResultScreen;
import com.nds.droid.framework.util.TestLog;

/**
 * @author prashanthnh
 * 
 */
public abstract class AsyncController {
    public static final int STATUS_INVALID = -1;

    public static final int STATUS_TESTCASE_COMPLETE = 0;

    public static final int STATUS_SUCCESS = 0;

    public static final int STATUS_ERROR = 1;

    public static final int STATUS_FAILURE = 2;

    public static final int STATUS_RESUME = 3;

    public static final int STATUS_TEST_SUITE_LIST_AQURIED = 4;

    public static final int STATUS_TEST_SUITE_LIST_NOT_AQURIED = 5;

    public static final int STATUS_TEST_CASE_CONFIG_AQURIED = 6;

    public static final int STATUS_TEST_CASE_CONFIG_NOT_AQURIED = 7;

    public static final int STATUS_SUITE_CONFIG_AQURIED = 8;

    public static final int STATUS_SUITE_CONFIG_NOT_AQURIED = 9;

	public static final int STATUS_MASTER_CONFIG_LINK_FILE_ACQUIRED = 10;

	public static final int STATUS_MASTER_CONFIG_LINK_FILE_NOT_ACQUIRED = 11;

    public static final int STATUS_STRESS_SUITE_TEST_CASE_NOT_PART_OF_EXPORTED_ENV_VAR = 12;

	public abstract void notifyStatus(int Status, Object O);

	protected abstract void setScreen(ResultScreen screen);

    /**
     * 
     * This method has to implemented to receive notifications from test cases &
     * test suites Window - Preferences - Java - Code Style - Code Templates
     */
    /** The timer. */
    private Timer timer = null;

    /** The l t task. */
    private LocalTimerTask localTimerTask;

    // protected abstract void resume();

    /**
     * The Class LocalTimerTask.
     */
    private class LocalTimerTask extends TimerTask {

	/*
	 * (non-Javadoc)
	 * 
	 * @see java.util.TimerTask#run()
	 */
	public void run() {
	    {
		TestLog.fwLog("Time Out Happened");
		notifyStatus(STATUS_RESUME, null);
	    }
	}
    }

    /**
     * Start timer.
     * 
     * @param timeOutForCallBack
     *            the time out for call back
     * 
     * @return the int
     */
    protected void startTimer(long timeOutForCallBack) {
	TestLog.fwLog("Asking for timer " + " Time Out:" + timeOutForCallBack);
	try {
	    if (timer != null) {
		timer.cancel();
		timer = null;
	    }

	    timer = new Timer();

	    if (localTimerTask != null) {
		localTimerTask.cancel();
		localTimerTask = null;
	    }

	    localTimerTask = new LocalTimerTask();
	    timer.schedule(localTimerTask, timeOutForCallBack);
	} catch (IllegalStateException e) {
	    e.printStackTrace();
	    TestLog.fwLog("Exception Caught:" + e.getMessage());
	}
    }

    protected void stopTimer() {
	if (timer != null) {
	    timer.cancel();
	    timer = null;
	}
	if (localTimerTask != null) {
	    localTimerTask.cancel();
	    localTimerTask = null;
	}
    }
}
