package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;

/* validate  setMaxResults   api  of AutoCompleteSearchFilter   by passing invalid parameter */
public class TestCase2 extends TestCase {
	private AutoCompleteSearchFilter acsFilter = null;
	private boolean exceptionRaised = false;
	private int setInvalidMaxSize;
	private TestCaseParam tcp = null;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		tcp = param;
		acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();

		try {
			setInvalidMaxSize = ParameterExtractor.getIntParamValue(tcp,
					"setInvalidMaxSize");
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException: while settting max results size");
			status = false;
		}
		return status;
	}

	public void execute() {
		try {
			acsFilter.setMaxResults(setInvalidMaxSize);
		} catch (IllegalArgumentException ex) {
			TestLog.debug("IllegalArgumentException");
			exceptionRaised = true;
		}
		if (exceptionRaised) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog
					.debug("TestCase Fail: IllegalArgumentException should raise ");
			setResult(FAIL);
		}
	}

	public void unInit() {
		acsFilter = null;
		tcp = null;
		exceptionRaised = false;
		setInvalidMaxSize = 0;
	}
}
