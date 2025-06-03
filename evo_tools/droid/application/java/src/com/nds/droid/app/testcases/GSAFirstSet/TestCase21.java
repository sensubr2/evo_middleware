package com.nds.droid.app.testcases.GSAFirstSet;


import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/*  validate   setCriteriaFlags  api of GlobalSearchFilter  by passing  invalid value*/
public class TestCase21 extends TestCase {
	private GlobalSearchFilter gsFilter = null;
	private long setCriteriaFlag = -1;
	private boolean exceptionRaised;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			status = true;
		} catch (Exception e) {
			TestLog.debug("Exception :while getting GlobalSearchFilter object");
			status = false;
		}
		return status;
	}

	public void execute() {

		try {
			gsFilter.setCriteriaFlags(setCriteriaFlag);
		} catch (IllegalArgumentException e) {
			TestLog.debug("Exception Raised");
			exceptionRaised = true;
		}

		if (exceptionRaised) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog
					.debug("TestCase Fail :IllegalArgumentException exception should raise ");
			setResult(FAIL);
		}
	}

	public void unInit() {
		gsFilter = null;
	}

}
