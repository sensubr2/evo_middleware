package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;

/* validate  setMaxResults   api  of AutoCompleteSearchFilter   by passing valid parameter */
public class TestCase1 extends TestCase {

	private AutoCompleteSearchFilter acsFilter = null;
	private boolean result = false;
	private int setMaxSize;
	private int getMaxSize;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
	
		acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
		setMaxSize = ParameterExtractor.getIntParamValue(param, "maxSize");
		try {
			acsFilter.setMaxResults(setMaxSize);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException : while setting max results");
			status = false;
		}
		return status;
	}

	public void execute() {

		getMaxSize = acsFilter.getMaxResults();

		if (setMaxSize == getMaxSize) {
			result = true;
		} else {
			result = false;
		}

		if (result) {
			setResult(PASS);
			TestLog.debug("TestCase Pass");
		} else {
			setResult(FAIL);
			TestLog.debug("TestCase Fail: accepted behaviour  MaxSize :"
					+ setMaxSize + "but actuall is " + getMaxSize);
		}
	}

	public void unInit() {
		acsFilter = null;
		result = false;
		setMaxSize = 0;
		getMaxSize = 0;
	}
}
