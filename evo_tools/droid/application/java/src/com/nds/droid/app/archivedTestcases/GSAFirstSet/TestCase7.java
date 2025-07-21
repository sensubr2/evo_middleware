package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;

/* validate setSearchLanguage   api  of AutoCompleteSearchFilter  by passing null value*/
public class TestCase7 extends TestCase {

	private AutoCompleteSearchFilter acsFilter = null;
	private boolean exceptionRaised = false;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {

		try {
			acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
			status = true;
		} catch (Exception e) {
			TestLog.debug("exception raised in init()");
			status = false;
		}
		return status;
	}

	public void execute() {

		try {
			acsFilter.setSearchLanguage(null);
		} catch (IllegalArgumentException e) {
			TestLog.debug("exception raised");
			exceptionRaised = true;
		}
		if (exceptionRaised) {
			TestLog.debug("Testcase Pass");
			setResult(PASS);
		} else {
			TestLog
					.debug("Testcase Fail:IllegalArgumentException should raise");
			setResult(FAIL);
		}
	}

	public void unInit() {
		acsFilter = null;
	}
}
