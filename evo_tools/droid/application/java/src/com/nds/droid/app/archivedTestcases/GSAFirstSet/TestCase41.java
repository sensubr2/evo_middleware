package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/*validate setSearchLanguage  api of GlobalSearchFilter  by passing  null value */
public class TestCase41 extends TestCase {
	private GlobalSearchFilter gsFilter = null;
	private String setSearchLanguage;
	private boolean exceptionRaised;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			setSearchLanguage = null;
			status = true;
		} catch (Exception e) {
			TestLog.debug("Exception Raised in init()");
			status = false;
		}

		return status;
	}

	public void execute() {
		try {
			gsFilter.setSearchLanguage(setSearchLanguage);
			TestLog.debug("setSearchLanguage  is setted");
		} catch (IllegalArgumentException e) {
			TestLog.debug("Exception Raised");
			exceptionRaised = true;
		}
		if (exceptionRaised) {
			TestLog.debug("TestCase Pass");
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
