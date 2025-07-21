package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;
/*validate setMinStarRating  api of GlobalSearchFilter  by passing  valid value */
public class TestCase34 extends TestCase{
	private GlobalSearchFilter gsFilter = null;
	private int setMinStarRating;
	private int getMinStarRating;
	private boolean staus;

	public boolean init(String sequenceId, TestCaseParam param) {
		
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		setMinStarRating = ParameterExtractor.getIntParamValue(param,
				"MinStarRating");
		 try {
			gsFilter.setMinStarRating(setMinStarRating);
			TestLog.debug("setMinStarRating  is setted");
			staus=true;
		} catch (IllegalArgumentException e) {
			 TestLog.debug("IllegalArgumentException in inti()");
			 staus=false;
		}
        return staus;
	}

	public void execute() {
		
		getMinStarRating=gsFilter.getMinStarRating();
	   
	   if(setMinStarRating==getMinStarRating)
	   {
			 TestLog.debug("TestCase Pass");
			 setResult(PASS);
		}
		else
		{
			TestLog.debug("TestCase Fail accepted behaviour: MinStarRating="
					+ setMinStarRating + " actuall behaviour is="
					+ getMinStarRating);
			setResult(FAIL);
		}
	}
	public void unInit() {
		gsFilter=null;
	}

	
}
