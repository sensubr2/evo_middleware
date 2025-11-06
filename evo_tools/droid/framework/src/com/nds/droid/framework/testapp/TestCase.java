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
 *  Task/Module Name    :  com.nds.droid.framework.testapp.TestCase
 *  File Name           :  TestCase.java
 *  Author              :  prashanthnh
 *
 *  Note                :  Test change to verify conditional workflow execution and report validation.
 *                         This triggers L3 workflow jobs for build/test validation.
 *                         Optimization: L3 tests run only when code changes affect middleware.
 ******************************************************************************/

package com.nds.droid.framework.testapp;

import com.nds.droid.framework.util.ResultScreen;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.util.TestResult;

/*
 * @(#) TestCase.java 
 */

public abstract class TestCase {// implements IRunnable{

	// Default test case result: treat as FAIL instead of ERROR
	//private static final int TC_DEFAULT = TestResult.TC_ERROR;
	private static final int TC_DEFAULT = TestResult.TC_FAIL;

	protected static final int FAIL = TestResult.TC_FAIL;

	protected static final int PASS = TestResult.TC_PASS;

	private int result = TC_DEFAULT;

	// Track if the test explicitly set a result (PASS/FAIL) vs leaving default
	private boolean resultSetExplicitly = false;

	private int state = TestResult.TC_NO_WAIT;

	private int timeOutForCallback = 0;

	private ResultScreen screen = null;

	private boolean rebootFlag = false; //added for reboot handling

	public TestCase() {
	}

	/**
	 * Inits the.
	 * 
	 * @param sequenceId
	 *            the sequence id
	 * @param param
	 *            the param
	 * 
	 * @return true, if successful
	 */
	public abstract boolean init(String sequenceId, TestCaseParam param);

	/**
	 * Execute.
	 */
	public abstract void execute();

	/**
	 * Un init.
	 */
	public abstract void unInit();

	protected final void setScreen(ResultScreen screen) {
		this.screen = screen;
	}

	protected final void showMessage(String message) {
		if (screen != null && message != null) {
			screen.showMessage(message);
		}
	}

	/**
	 * @deprecated please use new method{@link #stall(int timeOutForCallback)}
	 */

	protected final void wait(int timeOutForCallback) {
		stall(timeOutForCallback);
	}

	/**
	 * used to wait in the basic execution blocks of the Testcase, init(),
	 * execute() and uninit()
	 * 
	 * @param timeOutPeriod
	 *            time in milliseconds to wait
	 */

	protected final void stall(int timeOutPeriod) {
		timeOutForCallback = timeOutPeriod;
		state = TestResult.TC_WAIT;
		TestCaseController.getInstance().startTimer(timeOutPeriod);
	}

	/**
	 * @deprecated please use new method{@link #setResult(int result)}
	 */
	protected final void complete(int result) {
		setResult(result);
	}

	/**
	 * Sets the result of the testcase
	 * 
	 * @param result
	 *            the result, either PASS or FAIL
	 */

	protected final void setResult(int result) {
		TestLog.fwLog("Entering TestCase : setResult");
		this.result = result;
		this.resultSetExplicitly = true;
	}

	/**
	 * Indicates whether the test case explicitly set a PASS/FAIL result.
	 * If this returns false and result==TC_FAIL (the default), controllers should treat the test as 'in-progress'
	 * until the test case's execution phase is complete. After execution, if result is still TC_FAIL and was never
	 * set explicitly, controllers should then interpret this as a definitive FAIL.
	 */
	protected final boolean isTestResultSet() {
		return resultSetExplicitly;
	}

	protected final int getTimeOutPeriod() {
		TestLog.fwLog("Entering TestCase getTimeOutPeriod: ");
		return timeOutForCallback;
	}

	protected final int getResult() {
		TestLog.fwLog("Entering TestCase : getResult");
		return result;
	}

	/**
	 * to set reboot flag in reboot handling test case
	 * @param flag
	 */
	protected final void setRebootStatus(boolean flag) {
		TestLog.fwLog("In setRebootStatus ");
		this.rebootFlag = flag;
	}

	/**
	 * to get reboot flag
	 * @return flag
	 */
	protected final boolean getRebootStatus() {
		TestLog.fwLog("In getRebootStatus ");
		return this.rebootFlag;
	}

	/**
	 * @return the state
	 */
	protected final int getState() {
		return state;
	}

	/**
	 * @param state
	 *            the state to set
	 */
	protected final void setState(int state) {
		this.state = state;
	}
}
