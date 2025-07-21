package com.nds.droid.app.testcases.masterList;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceListFilter;

/* Set invalid network type in epgservicelistfilter */

public class GenericTestCase1 extends TestCase {

	private EPGServiceListFilter epgServiceListFilter;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("GenericTestCase1: In init()");

		epgServiceListFilter = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();

		TestLog
				.debug("GenericTestCase1: Creating instance of EPGServiceListFilter");

		return true;
	}

	public void execute() {

		TestLog.debug("GenericTestCase1: In execute()");

		try {
			epgServiceListFilter
					.setNetworkType(EPGServiceListFilter.NETWORK_TYPE_BROADCASTER_NETWORK
							| EPGServiceListFilter.NETWORK_TYPE_OTHER_NETWORK);

			setResult(FAIL);
			TestLog.debug("GenericTestCase1: TestCase FAIL)");

		} catch (InvalidParameterException e) {
			TestLog.debug("GenericTestCase1: InvalidParameterException : "
					+ e.getMessage() + ": PASS");

			setResult(PASS);
		}

	}

	public void unInit() {

		TestLog.debug("GenericTestCase1: Inside uninit()");

		epgServiceListFilter = null;

	}

}
