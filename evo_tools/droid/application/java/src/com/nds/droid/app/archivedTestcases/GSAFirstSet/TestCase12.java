package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/* validate  setCatalogueId  api of GlobalSearchFilter  by passing  valid value   */
public class TestCase12 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private int catalogID;
	
	private int getCatlogId;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		catalogID = ParameterExtractor.getIntParamValue(param, "catalogID");

		try {
			gsFilter.setCatalogueId(catalogID);
			TestLog.debug("cataolg id seted");
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException : while setting CatalogueId"
							+ e.getMessage());
			status = false;
		}
		return status;

	}

	public void execute() {

		try {
			getCatlogId = gsFilter.getCatalogueId();
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException : while getting CatalogueId"
							+ e.getMessage());
		}
		if (catalogID == getCatlogId) {
			setResult(PASS);
			TestLog.debug("TestCase Pass");
		} else {
			setResult(FAIL);
			TestLog.debug("TestCase Fail Excepted behaviour: catalog Id ="
					+ catalogID + " actuall behaviour is" + getCatlogId);

		}
	}

	public void unInit() {
		TestLog.debug("Un init");
		gsFilter = null;
	}
}
