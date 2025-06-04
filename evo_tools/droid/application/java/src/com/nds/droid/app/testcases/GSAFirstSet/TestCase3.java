package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.AutoCompleteSearchFilter;
import com.nds.epg.globalsearch.SearchFields;

/*  validate setSearchField  api  of AutoCompleteSearchFilter   by passing valid serachField  */
public class TestCase3 extends TestCase {
	private AutoCompleteSearchFilter acsFilter = null;
	private int setSearchField;
	private int getSearchField;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		acsFilter = AutoCompleteSearchFilter.getAutoCompleteSearchFilter();
		setSearchField = ParameterExtractor
				.getIntParamValue(param, "searchField");
		TestLog.debug("searchField =" + setSearchField);
		try {
			acsFilter.setSearchField(setSearchField);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException: while settting search field");
			status = false;
		}
		return status;
	}

	public void execute() {
		getSearchField = acsFilter.getSearchField();
		if (setSearchField == getSearchField) {
			TestLog.debug("Testcase Pass");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase Fail: accepted behaviour  SearchField :"
					+ setSearchField + "but actuall is " + getSearchField);
			setResult(FAIL);
		}
	}

	public void unInit() {

		acsFilter = null;

	}
}
