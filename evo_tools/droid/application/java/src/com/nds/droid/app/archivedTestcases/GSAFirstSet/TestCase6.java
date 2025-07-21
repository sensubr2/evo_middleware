package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;

/* validate setSearchLanguage   api  of AutoCompleteSearchFilter  by passing invalid language*/
public class TestCase6 extends TestCase {

	private AutoCompleteSearchFilter acsFilter = null;
	private String setInvalidSearchLanguage;
	private boolean exceptionRaised = false;

	public boolean init(String sequenceId, TestCaseParam param) {

		acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
		setInvalidSearchLanguage = ParameterExtractor.getStringParamValue(
				param, "InvalidSearchLanguage");

		return true;
	}

	public void execute() {
		try {
			acsFilter.setSearchLanguage(setInvalidSearchLanguage);
		} catch (IllegalArgumentException e) {
			TestLog.debug("exception raised");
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
