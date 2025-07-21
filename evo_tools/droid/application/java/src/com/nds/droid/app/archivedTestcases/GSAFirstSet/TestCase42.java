package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;


/*validate setSource  api of GlobalSearchFilter  by passing  valid value */
public class TestCase42 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private int setSource;
	private int getSource;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setSource = ParameterExtractor.getIntParamValue(param, "Source");
		try {
			gsFilter.setSource(setSource);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException  in init()");
			status = false;
		}
		return status;
	}

	public void execute() {
		getSource = gsFilter.getSource();

		if (setSource == getSource) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase Fail accepted behaviour: Source="
					+ setSource + " actuall behaviour is=" + getSource);
			setResult(FAIL);
		}
	}

	public void unInit() {
		gsFilter = null;
	}

}
