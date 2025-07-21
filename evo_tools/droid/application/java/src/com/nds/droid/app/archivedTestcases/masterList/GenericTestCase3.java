package com.nds.droid.app.testcases.masterList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.si.service.DVBServiceFilter;

/* Add a filter which is not an instance of EPGServiceListFilter into CompositeServiceListFilter */

public class GenericTestCase3 extends TestCase {

	private DVBServiceFilter serviceFilter;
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

			serviceFilter = (DVBServiceFilter) DVBServiceFilter
					.getDVBServiceFilter();

			if (serviceFilter != null) {
				TestLog
						.debug("adding serviceListFilter to compositeServiceFilter");
				compositeServiceFilter.add(serviceFilter);

				setResult(FAIL);
				TestLog
						.debug("epgServiceListFilter added to compositeServiceFilter");

			} else {
				TestLog.debug("serviceFilter is null : FAIL");
				setResult(FAIL);
			}
		} catch (ClassCastException e) {
			TestLog.debug("ClassCastException " + e.getMessage() + ":PASS");
			setResult(PASS);
		}

	}

	public void unInit() {

		TestLog.debug("Inside uninit()");

		compositeServiceFilter = null;

		serviceFilter = null;

	}

}
