package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;

/*validate setTimeLimit  api of AutoCompleteSearchFilter  by passing  valid value*/
public class TestCase10 extends TestCase {
	private AutoCompleteSearchFilter acsFilter = null;
	private int setTimeLimit;
	
	private boolean result;
	private int timeLimit;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
		setTimeLimit = ParameterExtractor.getIntParamValue(param, "setTimeLimit");
		try {
			acsFilter.setTimeLimit(setTimeLimit);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException : while setting set time limit"
							+ e.getMessage());
			status = false;
		}
		return status;
	}

	public void execute() {

		try {
			timeLimit = acsFilter.getTimeLimit();
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException : while getting set time limit"
							+ e.getMessage());
		}
		if (setTimeLimit == timeLimit) {
			result = true;
		}

		if (result) {
			setResult(PASS);
			TestLog.debug("TestCase Pass");
		} else {
			TestLog.debug("TestCase Fail Excepted value of TimeLimit is ="
					+ setTimeLimit + " but actuall is  " + timeLimit);
			setResult(FAIL);
		}
	}

	public void unInit() {
		acsFilter = null;
	}
}
