package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/*validate setTimeLimit  api of GlobalSearchFilter  by passing  valid value*/
public class TestCase54 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private  int setTimeLimit;
	private  int getTimeLimit;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setTimeLimit = ParameterExtractor.getIntParamValue(param, "TimeLimit");
		try {
			gsFilter.setTimeLimit(setTimeLimit);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException in init");
			status = false;

		}
		return status;
	}

	public void execute() {
		getTimeLimit = gsFilter.getTimeLimit();
		if (setTimeLimit == getTimeLimit) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase Fail: accepted behaviour  TimeLimit :"
					+ setTimeLimit + "but actuall is " + getTimeLimit);
			setResult(FAIL);

		}
	}

	public void unInit() {
		gsFilter = null;
	}

}
