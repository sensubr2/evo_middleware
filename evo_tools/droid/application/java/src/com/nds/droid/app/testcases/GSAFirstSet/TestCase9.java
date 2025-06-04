package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;

/* validate setSource    api of AutoCompleteSearchFilter  by passing  invalid value*/
public class TestCase9 extends TestCase {
	private AutoCompleteSearchFilter acsFilter = null;
	private int sourceType;
	private boolean exceptionRaised;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {

		try {
			acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
			sourceType = ParameterExtractor.getIntParamValue(param,
					"sourceType");
			status = true;
		} catch (Exception e) {
			TestLog.debug("Exception in init()");
			status = false;
		}
		return status;
	}

	public void execute() {
		try {
			acsFilter.setSource(sourceType);
		} catch (IllegalArgumentException e) {
			TestLog.debug("Exception Raised");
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
	}

}
