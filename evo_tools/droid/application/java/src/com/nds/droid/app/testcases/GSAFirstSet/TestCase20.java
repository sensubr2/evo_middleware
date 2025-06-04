package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/* validate   setCriteriaFlags  api of GlobalSearchFilter  by passing  valid value */
public class TestCase20 extends TestCase {
	private GlobalSearchFilter gsFilter = null;
	private long setCriteriaFlag;
	private long getCriteriaFlag;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setCriteriaFlag = ParameterExtractor.getIntParamValue(param,
				"CriteriaFlag");

		try {
			gsFilter.setCriteriaFlags(setCriteriaFlag);
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException in init()");
			status = false;
		}
		return status;
	}

	public void execute() {
		getCriteriaFlag = gsFilter.getCriteriaFlags();
		if (setCriteriaFlag == getCriteriaFlag) {
			setResult(PASS);
			TestLog.debug("TestCase PAss");
		} else {
			TestLog.debug("TestCase Fail Excepted behaviour: CriteriaFlags="
					+ setCriteriaFlag + " actuall behaviour is"
					+ getCriteriaFlag);
			setResult(FAIL);
		}

	}

	public void unInit() {
		gsFilter = null;
	}

}
