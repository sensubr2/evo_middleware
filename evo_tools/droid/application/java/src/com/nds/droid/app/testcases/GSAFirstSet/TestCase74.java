package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/* validate  setSubtitleLanguage  api of GlobalSearchFilter  by passing  invalid value  */
public class TestCase74 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private String subLang;
	private boolean exceptionRaised;


	public boolean init(String sequenceId, TestCaseParam param) {
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		subLang = null;
		return true;
	}

	public void execute() {
		try {
			gsFilter.setSubtitleLanguage(subLang);
			TestLog.debug("pass invalid value to setSubtitleLanguage api");
		} catch (IllegalArgumentException e) {
			TestLog.debug("Exception Raised");
			exceptionRaised = true;
		}
		if (exceptionRaised) {
			setResult(PASS);
			TestLog.debug("TestCase Pass");
		} else {
			setResult(FAIL);
			TestLog
					.debug("TestCase Fail Excepted behaviour:IllligalArgumentException should Raised ");

		}
	}

	public void unInit() {
		gsFilter = null;
	}
}
