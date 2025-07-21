package com.nds.droid.app.testcases.masterList;

import com.nds.droid.app.helper.ServiceQueryHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceListFilter;

/* Set epgservicelistfilter with invalid EIT INFO */

public class GenericTestCase37 extends TestCase {

	private EPGServiceListFilter epgServiceListFilter;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init()");

		epgServiceListFilter = (EPGServiceListFilter) EPGServiceListFilter
				.getEPGServiceListFilter();

		try {
			ServiceQueryHelper.setEPGServiceListFilter(epgServiceListFilter);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException : " + e.getMessage());
			return false;
		}

		return true;
	}

	public void execute() {

		TestLog.debug("Inside execute()");

		try {

			TestLog
					.debug("Setting epgservicelistfilter with both EIT_PF and EIT_SCH");
			epgServiceListFilter
					.setServiceFilterWithEITInfo(EPGServiceListFilter.EIT_INFO_PF
							| EPGServiceListFilter.EIT_INFO_SCH);

			TestLog
					.debug("EPGServiceListFilter Set with invalid EIT INFO : FAIL");
			setResult(FAIL);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException : " + e.getMessage());
			setResult(PASS);
		}

	}

	public void unInit() {

		TestLog.debug("Inside uninit()");

		epgServiceListFilter = null;

	}

}
