package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.ContentType;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/*validate   setContentType  api of GlobalSearchFilter  by passing  valid value */
public class TestCase18 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private int setContentType;
	private int getContentType;
	private boolean status;


	public boolean init(String sequenceId, TestCaseParam param) {
		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setContentType = ParameterExtractor
				.getIntParamValue(param, "ContentType");
		try {
			gsFilter.setContentType(setContentType);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IlligalArgumentException " + e.getMessage());
			status = false;
		}
		return status;
	}

	public void execute() {
		getContentType = gsFilter.getContentType();
		if (getContentType == setContentType) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase Fail Excepted behaviour: ContentType="
					+ ContentType.ALL + " actuall behaviour is"
					+ getContentType);
			setResult(FAIL);
		}
	}

	public void unInit() {
		gsFilter = null;
	}

}
