package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/*validate  setString  api of GlobalSearchFilter  by passing  valid value */
public class TestCase48 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private String setSearchString;
	private String getSearchString;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setSearchString = ParameterExtractor.getStringParamValue(param,
				"SearchString");
		try {
			gsFilter.setSearchString(setSearchString);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException in init()");
			status = false;
		}
		return status;
	}

	public void execute() {
		getSearchString = gsFilter.getSearchString();
		if (setSearchString.equals(getSearchString)) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase Fail: accepted behaviour Search String:"
					+ setSearchString + "but actuall is " + getSearchString);
			setResult(FAIL);

		}
	}

	public void unInit() {
		gsFilter = null;
	}

}
