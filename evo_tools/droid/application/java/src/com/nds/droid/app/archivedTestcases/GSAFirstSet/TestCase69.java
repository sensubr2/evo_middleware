package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/* validate  setBroadcasterName  api of GlobalSearchFilter  by passing  valid value   */
public class TestCase69 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private String broadcasterName;

	private String getBroadcasterName;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		broadcasterName = ParameterExtractor.getStringParamValue(param, "broadcasterName");

		try {
			gsFilter.setBroadcasterName(broadcasterName);
			TestLog.debug("broadcasterName id seted");
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException : while setting broadcasterName"
							+ e.getMessage());
			status = false;
		}
		return status;

	}

	public void execute() {

		try {
			getBroadcasterName = gsFilter.getBroadcasterName();
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException : while getting BroadcasterName"
							+ e.getMessage());
		}
		if (broadcasterName == getBroadcasterName) {
			setResult(PASS);
			TestLog.debug("TestCase Pass");
		} else {
			setResult(FAIL);
			TestLog.debug("TestCase Fail Excepted behaviour: broadcasterName="
					+ broadcasterName + " actuall behaviour is" + getBroadcasterName);

		}
	}

	public void unInit() {
		TestLog.debug("Un init");
		gsFilter = null;
	}
}
