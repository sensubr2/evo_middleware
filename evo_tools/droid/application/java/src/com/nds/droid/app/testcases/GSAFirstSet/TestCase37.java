package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;


/*validate setPosterMediaClassificationId  api of GlobalSearchFilter  by passing  invalid value */
public class TestCase37 extends TestCase {

	 
	private int setPosterMediaClassificationId;
	private boolean exceptionRaised;
	private GlobalSearchFilter gsFilter;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			setPosterMediaClassificationId = ParameterExtractor.getIntParamValue(
					param, "PosterMediaClassificationId");
			status=true;
		} catch (Exception e) {
			TestLog.debug("Exception Raised in inti()");
		  status=false;	
		}

		return status;
	}

	public void execute() {
		try {
			gsFilter
					.setPosterMediaClassificationId(setPosterMediaClassificationId);
			TestLog.debug("setPosterMediaClassificationId  is setted");
		} catch (IllegalArgumentException e) {
			TestLog.debug("Exception Raised");
			exceptionRaised = true;
		}
		if (exceptionRaised) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog
					.debug("Testcase Fail:IllegalArgumentException should raise");
			setResult(FAIL);
		}
	}

	public void unInit() {
		gsFilter = null;
	}

}
