package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter; 

/*validate   setClassificationId  api of GlobalSearchFilter  by passing  invalid value  */
public class TestCase17 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private int setInvalidClassificationId;
	private boolean exceptionRaised;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		
		setInvalidClassificationId = ParameterExtractor.getIntParamValue(param,
				"setInvalidClassificationId");
		return true;
	}

	public void execute() {

		try {
			gsFilter.setClassificationId(setInvalidClassificationId);
		} catch (IllegalArgumentException e) {
			TestLog.debug("Exception Raised");
			exceptionRaised = true;
		}

		if (exceptionRaised) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.debug("IllegalArgumentException  Should raise ");
			setResult(FAIL);
		}
	}

	public void unInit() {
		gsFilter = null;
	}
}
