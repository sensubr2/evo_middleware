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
 *  Task/Module Name    :  com.nds.droid.framework.parser.TestCaseInfo
 *  File Name           :  TestCaseInfo.java
 *  Author              :  marimuthup
 *
 *****************************************************************************
 */
package com.nds.droid.framework.parser;

import java.util.Vector;

import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * TestCaseInfo - Value object that represents each TestCase tag and its
 * attributes
 * 
 * @author marimuthup
 * 
 */
public class TestCaseInfo {

	private Suite suite = null;
	private Vector sequenceVector = null;

	private String name = null;

	private String desc = null;

	private boolean imageCaptureFlag = true;

	String currentSequenceName = null;

	TestCaseParam currentTestCaseParam = null;

	public TestCaseInfo() {
		TestLog.fwLog("Entering TestCaseInfo : constructor");
		sequenceVector = new Vector();
	}

	public Vector getSequenceVector() {
		TestLog.fwLog("Entering TestCaseInfo : getSequenceVector");
		return sequenceVector;
	}

	public void addSequence(SequenceInfo sequence) {
		TestLog.fwLog("Entering TestCaseInfo : addSequenceVO");
		sequenceVector.addElement(sequence);
	}

	public String getName() {
		TestLog.fwLog("Entering TestCaseInfo : getName");
		return name;
	}

	public void setName(String name) {
		TestLog.fwLog("Entering TestCaseInfo : setName");
		this.name = name;
	}

	public String getDesc() {
		TestLog.fwLog("Entering TestCaseInfo : getDesc");
		return desc;
	}

	public void setDesc(String desc) {
		TestLog.fwLog("Entering TestCaseInfo : setDesc");
		this.desc = desc;
	}

	public void cleanup() {
		TestLog.fwLog("Entering TestCaseInfo : cleanup");
		if (name != null) {
			name = null;
		}

		if (desc != null) {
			desc = null;
		}

		if (sequenceVector != null) {
			sequenceVector.removeAllElements();
			sequenceVector = null;
		}

		if (currentSequenceName != null) {
			currentSequenceName = null;
		}

		if (currentTestCaseParam != null) {
			currentTestCaseParam = null;
		}
	}

	/**
	 * @return the suite
	 */
	public Suite getSuite() {
		return suite;
	}

	/**
	 * @param suite
	 *            the suite to set
	 */
	public void setSuite(Suite suite) {
		this.suite = suite;
	}

	public String getCurrentSequenceName() {
		return currentSequenceName;
	}

	public void setCurrentSequenceName(String currentSequenceName) {
		this.currentSequenceName = currentSequenceName;
	}

	public TestCaseParam getCurrentTestCaseParam() {
		return currentTestCaseParam;
	}

	public void setCurrentTestCaseParam(TestCaseParam currentTestCaseParam) {
		this.currentTestCaseParam = currentTestCaseParam;
	}

	public void setImageCaptureFlag(boolean captureFlag) {
		imageCaptureFlag = captureFlag;
	}

	public boolean getImageCaptureFlag() {
		return imageCaptureFlag;
	}

	public String toString() {
		return "TestCaseInfo [suite=" + suite + ", sequenceVector="
				+ sequenceVector + ", name=" + name + ", desc=" + desc
				+ ", imageCaptureFlag=" + imageCaptureFlag
				+ ", currentSequenceName=" + currentSequenceName
				+ ", currentTestCaseParam=" + currentTestCaseParam + "]";
	}
}
