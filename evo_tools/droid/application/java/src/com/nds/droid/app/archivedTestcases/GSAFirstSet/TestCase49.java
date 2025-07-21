package com.nds.droid.app.testcases.GSAFirstSet;


import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/*validate  setString  api of GlobalSearchFilter  by passing  null value */
public class TestCase49 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private String setSearchString;
	private boolean exceptionRaised;
	private boolean status;
	public boolean init(String sequenceId, TestCaseParam param) {
		try {
			gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
			setSearchString = null;
			status=true;
		} catch (Exception e) {
			 TestLog.debug("Exception Raised in iniT()");
			 status=false;
		}
		return status;
	}
	public void execute() {
		try{
		gsFilter.setSearchString(setSearchString);
		}
		catch (IllegalArgumentException e) {
		  TestLog.debug("Exception Raised"); 
		 exceptionRaised=true;
		}
		if (exceptionRaised) {
			TestLog.debug("TestCase Pass");
			setResult(PASS);
		} else {
			TestLog.debug("TestCase Fail:IllegalArgumentException should be raised ");
			setResult(FAIL);
		}
	}
	public void unInit() {
		gsFilter = null;
	}

}
