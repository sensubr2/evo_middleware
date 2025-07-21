package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;

/*  validate setSearchField  api of AutoCompleteSearchFilter  by passing invalid serachField  */
public class TestCase4 extends TestCase {
	private AutoCompleteSearchFilter acsFilter = null;
	private boolean exceptionRaised = false;
	private int setInvalidSearchField;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {

		try {

			acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
			setInvalidSearchField = ParameterExtractor.getIntParamValue(param,
					"searchField");
			status = true;
		} catch (Exception e) {
			TestLog.debug("Exception Raised in init()");
			status = false;
		}

		return status;
	}

	public void execute() {
		try {
			acsFilter.setSearchField(setInvalidSearchField);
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
		exceptionRaised = false;

	}

}
