/* ***************************************************************************
 *  Created on Feb 9, 2009
 *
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
 *  Task/Module Name    :  com.nds.droid.framework.testapp.Suite
 *  File Name           :  Suite.java
 *  Author              :  prashanthnh
 *
 ******************************************************************************/

package com.nds.droid.framework.testapp;

import com.nds.droid.framework.parser.SuiteInfo;
import com.nds.droid.framework.util.ResultScreen;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.util.TestResult;

/**
 * The abstract methods exported by this class has to be implemeted by each
 * suite.
 * 
 * @author basavantak
 */

public abstract class Suite {// implements IRunnable{

	private static final int TC_DEFAULT = TestResult.TC_ERROR;
	protected static final int FAIL = TestResult.TC_FAIL;
	protected static final int PASS = TestResult.TC_PASS;
	private int result = TC_DEFAULT;
	private int state = TestResult.TC_NO_WAIT;
	private int timeOutForCallback = 0;
	private String suiteName;
	private ResultScreen screen;
	SuiteInfo suiteInfo = null;

	public Suite() {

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
	public abstract void init(TestCaseParam param);

	/**
	 * Un init.
	 */
	public abstract void unInit();

	public final void setName(String name) {
		TestLog.fwLog("setSuiteName for Suite :" + name);
		suiteName = name;
	}

	public final String getName() {
		return suiteName;
	}

	public final void execute() {
	};

	/**
	 * @deprecated please use new method{@link #setResult(int result)}
	 */
	protected final void complete(int result) {
		setResult(result);
	}

	/**
	 * Sets the result of the Suite
	 * 
	 * @param result
	 *            the result either PASS or FAIL
	 */

	protected final void setResult(int result) {
		TestLog.fwLog("Entering Suite : setResult");
		this.result = result;
	}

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
	 * function used to wait in the basic execution blocks of the suite, init(),
	 * execute() and uninit()
	 * 
	 * @param timeOutForCallback
	 *            amount in milliseconds to wait
	 */

	protected final void stall(int timeOutForCallback) {
		this.timeOutForCallback = timeOutForCallback;
		state = TestResult.TC_WAIT;
		TestHarnessController.getInstance().startTimer(timeOutForCallback);
	}

	public final int getTimeOutForCallback() {
		return timeOutForCallback;
	}

	public final int getResult() {
		return result;
	}

	/**
	 * @return the state
	 */
	public final int getState() {
		return state;
	}

	/**
	 * @return the suiteInfo
	 */
	public SuiteInfo getSuiteInfo() {
		return suiteInfo;
	}

	/**
	 * @param suiteInfo the suiteInfo to set
	 */
	public void setSuiteInfo(SuiteInfo suiteInfo) {
		this.suiteInfo = suiteInfo;
	}
}
