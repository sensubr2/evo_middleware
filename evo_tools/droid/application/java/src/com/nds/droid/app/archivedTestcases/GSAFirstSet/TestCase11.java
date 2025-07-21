package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;

/*validate setTimeLimit  api of AutoCompleteSearchFilter  by passing  invalid value  */
public class TestCase11 extends TestCase {
	private AutoCompleteSearchFilter acsFilter = null;
	private int setInvlaidTimeLimit;
	private boolean exceptionRaised;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
	
		acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();

		try {
			setInvlaidTimeLimit = ParameterExtractor.getIntParamValue(param,
					"setInvalidTimeLimit");
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException raised while settig  TimeLimit");
			status = false;
		}
		return status;

	}

	public void execute() {
		try {
			acsFilter.setTimeLimit(setInvlaidTimeLimit);
		} catch (IllegalArgumentException e) {
			TestLog.debug("Exception Raised ");
			exceptionRaised = true;
		}

		if (exceptionRaised) {
			TestLog.debug("Testcase Pass");
			setResult(PASS);
		} else {
			TestLog
					.debug("TestCase Fail---TestCase should raise IllegalArgumentException");
			setResult(FAIL);
		}
	}

	public void unInit() {
		acsFilter = null;
		exceptionRaised = false;

	}

}
