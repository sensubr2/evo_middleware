package com.nds.droid.app.testcases.masterList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.servicequery.CompositeServiceFilter;

/* Add a null object into CompositeServiceListFilter */

public class GenericTestCase2 extends TestCase {

	private CompositeServiceFilter compositeServiceFilter;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init()");

		compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();

		TestLog.debug("Creating an instance of CompositeServiceFilter");

		return true;
	}

	public void execute() {

		TestLog.debug("Inside execute()");

		try {

			TestLog.debug("Adding null to compositeServiceFilter");
			compositeServiceFilter.add(null);

			setResult(FAIL);
			TestLog
					.debug("epgServiceListFilter added to compositeServiceFilter : FAIL");

		} catch (IllegalArgumentException e) {
			TestLog.debug("Exception : " + e.getMessage() + ": PASS");
			setResult(PASS);
		}

	}

	public void unInit() {

		TestLog.debug("Inside uninit()");

		compositeServiceFilter = null;

	}

}
