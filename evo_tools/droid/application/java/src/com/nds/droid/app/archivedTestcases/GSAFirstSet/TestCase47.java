package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/* validate setStartYearOfRelease  api of GlobalSearchFilter  by passing  invalid value */
public class TestCase47 extends TestCase {

	GlobalSearchFilter gsFilter = null;
	int setStartYearOfRelease;
	boolean exceptionRaised;
	TestCaseParam tcp;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			tcp = param;
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			setStartYearOfRelease = ParameterExtractor.getIntParamValue(tcp,
					"StartYearOfRelease");
			status = true;
		} catch (Exception e) {
			TestLog.debug("Exception Raised in init()");
			status = false;
		}

		return status;
	}

	public void execute() {

		try {
			gsFilter.setStartYearOfRelease(setStartYearOfRelease);
			TestLog.debug("EndYearOfRelease is setted");
		} catch (IllegalArgumentException e) {
			TestLog.debug("Exception Raised");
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
		gsFilter = null;
	}

}
