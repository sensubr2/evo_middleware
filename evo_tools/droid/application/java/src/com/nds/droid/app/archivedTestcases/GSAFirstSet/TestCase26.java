package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter; 

/*validate setMaxEvent    api of GlobalSearchFilter  by passing  valid value */
public class TestCase26 extends TestCase{
	private GlobalSearchFilter gsFilter = null;
	private int setMaxEventNumber;
	private int getMaxEventNumber;
	private boolean status;
	public boolean init(String sequenceId, TestCaseParam param) {

		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setMaxEventNumber=ParameterExtractor.getIntParamValue(param,
		"setMaxEventNumber");
		try {
			gsFilter.setMaxResults(setMaxEventNumber);
			status=true;
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException : in init()");
			status=false;
		}
		return status;
	}
	public void execute() {
		
		getMaxEventNumber=gsFilter.getMaxResults();
		
		if(setMaxEventNumber==getMaxEventNumber)
		{
			 TestLog.debug("TestCase Pass");
			 setResult(PASS);
		}
		else
		{
			TestLog.debug("TestCase Fail accepted behaviour: MaxEventNumber="
					+ setMaxEventNumber + " actuall behaviour is"
					+ getMaxEventNumber);
			setResult(FAIL);
		}
		
	}
	public void unInit() {
	
		gsFilter=null;
	}

	
}
