package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/*validate setSearchField  api of GlobalSearchFilter  by passing  valid value  */
public class TestCase38 extends TestCase {
	private GlobalSearchFilter gsFilter = null;
	private int setSearchField;
	private int getSearchField;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();

		setSearchField = ParameterExtractor
				.getIntParamValue(param, "SearchField");

		try {
			gsFilter.setSearchField(setSearchField);
			TestLog.debug("setSearchField  is setted");
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException in init()");
			status = false;
		}
		return status;
	}

	public void execute() {
		getSearchField = gsFilter.getSearchField();

		if (setSearchField == getSearchField) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase Fail accepted behaviour: SearchField="
					+ setSearchField + " actuall behaviour is="
					+ getSearchField);
			setResult(FAIL);
		}
	}

	public void unInit() {
		gsFilter = null;
	}

}
