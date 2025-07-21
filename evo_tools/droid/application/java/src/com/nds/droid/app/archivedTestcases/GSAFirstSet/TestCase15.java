package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchException;
import com.nds.epg.globalsearch.GlobalSearchFilter;
import com.nds.epg.si.event.EventCategory;

/*validate   setCategory  api of GlobalSearchFilter  by passing  null value */
public class TestCase15 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private EventCategory eventCategory = null;
	private boolean exceptionRaised;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {

		try {
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			status = true;
		} catch (Exception e) {
			TestLog.debug("Exception   " + e.getMessage());
			status = false;
		}
		return status;
	}

	public void execute() {

		try {
			gsFilter.setCategory(eventCategory);
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException: Raised");
			exceptionRaised = true;
		}

		if (exceptionRaised) {
			TestLog.debug("TestCase pass");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase Fail");
			setResult(FAIL);

		}

	}

	public void unInit() {
		gsFilter = null;
		eventCategory = null;
		exceptionRaised = false;
	}

}
