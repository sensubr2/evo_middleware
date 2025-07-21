package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/* validate  setCountryOfProduction  api of GlobalSearchFilter  by passing  valid value   */
public class TestCase75 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private String countryOfProduction;

	private String getCountryOfProduction;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		countryOfProduction = ParameterExtractor.getStringParamValue(param, "countryOfProduction");

		try {
			gsFilter.setCountryOfProduction(countryOfProduction);
			TestLog.debug("countryOfProduction id seted");
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException : while setting countryOfProduction"
							+ e.getMessage());
			status = false;
		}
		return status;

	}

	public void execute() {

		try {
			getCountryOfProduction = gsFilter.getCountryOfProduction();
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException : while getting countryOfProduction"
							+ e.getMessage());
		}
		if (countryOfProduction == getCountryOfProduction) {
			setResult(PASS);
			TestLog.debug("TestCase Pass");
		} else {
			setResult(FAIL);
			TestLog.debug("TestCase Fail Excepted behaviour: countryOfProduction="
					+ countryOfProduction + " actuall behaviour is" + getCountryOfProduction);

		}
	}

	public void unInit() {
		TestLog.debug("Un init");
		gsFilter = null;
	}
}
