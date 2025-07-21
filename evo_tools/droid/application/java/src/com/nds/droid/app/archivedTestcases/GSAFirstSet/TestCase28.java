package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter; 

/* validate setMaxParentalRating  api of GlobalSearchFilter  by passing  valid value */
public class TestCase28 extends TestCase {
	private GlobalSearchFilter gsFilter = null;
	private int setMaxParentalRating;
	private int getMaxParentalRating;
	private boolean status;
	
	
	public boolean init(String sequenceId, TestCaseParam param) {
		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setMaxParentalRating = ParameterExtractor.getIntParamValue(param,
				"MaxParentalRating");
		 try {
			gsFilter.setMaxParentalRating(setMaxParentalRating);
			TestLog.debug("MaxParentalRating  is setted");
			status=true;
		} catch (IllegalArgumentException e) {
			 TestLog.debug("IllegalArgumentException :in init()");
			 status=false;
		}
		return status;
		
	}

	public void execute() {
		
		getMaxParentalRating=gsFilter.getMaxParentalRating();

		if(setMaxParentalRating==getMaxParentalRating)
		{
			 TestLog.debug("TestCase Pass");
			 setResult(PASS);
		}
		else
		{
			TestLog.debug("TestCase Fail accepted behaviour: MaxParentalRating="
					+ setMaxParentalRating + " actuall behaviour is"
					+ getMaxParentalRating);
			setResult(FAIL);
		}
		
	}

	public void unInit() {
		gsFilter = null;
	}

}
